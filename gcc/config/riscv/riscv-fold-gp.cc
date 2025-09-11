/* fold-gp pass for RISC-V.
   Copyright (C) 2018-2024 Free Software Foundation, Inc.

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 3, or (at your option)
any later version.

GCC is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with GCC; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

#define IN_TARGET_CODE 1

#include "config.h"
#include "system.h"
#include "coretypes.h"
#include "tm.h"
#include "rtl.h"
#include "backend.h"
#include "regs.h"
#include "target.h"
#include "memmodel.h"
#include "emit-rtl.h"
#include "df.h"
#include "predict.h"
#include "tree-pass.h"
#include "cfgrtl.h"

/*
This optimization is mainly to explain the low address of ADDI to the memory offset of ld/st,
reducing the low address calculation instructions.
1) Without GP relaxation
lui + addi + add/add.uw/shxadd/shxadd.uw + ld/st ---> lui + add/add.uw/shxadd/shxadd.uw + ld/st (iff addend == 0)
lui + addi + addi + add/add.uw/shxadd/shxadd.uw + ld/st ---> lui + add/add.uw/shxadd/shxadd.uw + ld/st (iff addend > 0)
 2) With GP relaxation
lui + addi + add/add.uw/shxadd/shxadd.uw + ld/st ---> add/add.uw/shxadd/shxadd.uw + ld/st
*/

namespace {

const pass_data pass_data_fold_gp =
{
  RTL_PASS, /* type */
  "fold_gp", /* name */
  OPTGROUP_NONE, /* optinfo_flags */
  TV_NONE, /* tv_id */
  0, /* properties_required */
  0, /* properties_provided */
  0, /* properties_destroyed */
  0, /* todo_flags_start */
  0, /* todo_flags_finish */
};

class pass_fold_gp : public rtl_opt_pass
{
public:
  pass_fold_gp (gcc::context *ctxt)
    : rtl_opt_pass (pass_data_fold_gp, ctxt)
  {}

  /* opt_pass methods: */
  virtual bool gate (function *)
    {
      return optimize > 0;
    }
  virtual unsigned int execute (function *);

private:

  void analyze_and_transform (rtx_insn *hi, rtx_insn *lo, rtx_insn *add, rtx_insn *mem);
  bool detectFoldable(rtx_insn *high_insn, rtx_insn *&lo_insn);
  rtx getMemAddrAndOffset (rtx_insn *mem);
  // In this case, where a struct accesses a non-first element, the memory's Offset is not zero,
  // we can update the hi/lo's symbol with the memory's offset.
  void merge_mem_offset_into_symbol (rtx_insn *&hi, rtx_insn *&lo, rtx_insn *mem);
  // In this case, where the addi offset is not zero and addi only oneUse in add insn,
  // we can directly remove the addi insn and update the hi/lo's symbol with the addi's offset.
  void remove_addi_and_merge_addioff(rtx_insn *&hi_insn, rtx_insn *&lo_insn, rtx_insn *&add_insn);
  bool foldGPIntoMemoryOps(rtx_insn *lo, rtx_insn *&add, rtx_insn *&mem);
}; // class pass_fold_gp

/*
  Iff the insn has only one used insn, and use_insn can't be used in JUMP or CALL,
  and except the DEBUG Insn.
*/
static bool hasOneUse (rtx_insn *insn, rtx dest, rtx_insn *&use_insn)
{
  if (!REG_P(dest))
    return false;

  df_ref use;
  int use_count = 0;
  unsigned int regno = REGNO (dest);

  for (use = DF_REG_USE_CHAIN (regno); use; use = DF_REF_NEXT_REG (use))
  {
    if (!DF_REF_INSN_INFO(use))
      continue;

    if (CALL_P (DF_REF_INSN (use)) || JUMP_P (DF_REF_INSN (use)))
      return false;

    if (DEBUG_INSN_P (DF_REF_INSN (use)))
      continue;

    use_count++;
    use_insn = DF_REF_INSN (use);
  }

  if (use_count == 1 && use_insn)
    return true;

  return false;
}

/* Symbol Bind is not local can be optimize */
static bool symbol_binds_local_p (const_rtx x)
{
  if (SYMBOL_REF_P (x))
    return (SYMBOL_REF_DECL (x)
	    ? targetm.binds_local_p (SYMBOL_REF_DECL (x))
	    : SYMBOL_REF_LOCAL_P (x));
  else
    return false;
}

/*
Detect the patterns:
(set (reg/f:DI 137)
     (high:DI (symbol_ref:DI ("sym"))))
(set (reg/f:DI 138)
     (lo_sum:DI (reg/f:DI 137) (symbol_ref:DI ("sym"))))

The pattern is only accepted if:
1. The first instruction has only one use, which is in the LO_SUM
2. The symbol need is the Global Address or anchor symbols
*/
bool pass_fold_gp::detectFoldable(rtx_insn *hi_insn, rtx_insn *&lo_insn) {
  rtx hi_set = single_set (hi_insn);
  if (hi_set == NULL_RTX)
    return false;

  if (GET_CODE (SET_SRC (hi_set)) != HIGH)
    return false;

  rtx hi_sym = XEXP (SET_SRC (hi_set), 0);
  if (GET_CODE (hi_sym) != SYMBOL_REF)
    return false;

  // Allow non-local symbols or anchor symbols
  if (symbol_binds_local_p (hi_sym) && !SYMBOL_REF_ANCHOR_P (hi_sym))
    return false;

  if (!hasOneUse(hi_insn, SET_DEST (hi_set), lo_insn))
    return false;

  rtx lo_set = single_set (lo_insn);
  if (lo_set == NULL_RTX)
    return false;

  if (GET_CODE (SET_SRC (lo_set)) != LO_SUM)
    return false;

  rtx lo_sym = XEXP (SET_SRC (lo_set), 1);
  if (GET_CODE (lo_sym) != SYMBOL_REF)
    return false;

  // Allow non-local symbols or anchor symbols
  if (symbol_binds_local_p (lo_sym) && !SYMBOL_REF_ANCHOR_P (lo_sym))
    return false;

  return true;
}

rtx pass_fold_gp::getMemAddrAndOffset (rtx_insn *mem) {
  if (!mem)
    return NULL_RTX;

  rtx mem_dst = SET_DEST (PATTERN (mem));
  rtx mem_src = SET_SRC (PATTERN (mem));

  if (MEM_P (mem_src))
    return XEXP (mem_src, 0);
  else if (MEM_P (mem_dst))
    return XEXP (mem_dst, 0);
  else if ((GET_CODE (mem_src) == ZERO_EXTEND ||
      GET_CODE (mem_src) == SIGN_EXTEND) && MEM_P(XEXP (mem_src, 0))) 
    return XEXP (XEXP (mem_src, 0), 0);

  return NULL_RTX;
}

// we have two cases to update the symbol with new offset:
// 1. mem access with offset, we can directly update the symbol with mem's offset
// 2. remove addi and update the symbol with addi's offset
static void update_symbol_offset (rtx_insn *&hi, rtx_insn *&lo,
                                  HOST_WIDE_INT offset) {
  rtx old_sym = XEXP (SET_SRC (PATTERN (hi)), 0);
  rtx new_sym = NULL_RTX;

  // if the old symbol is already a plus of symbol with offset, we can directly
  // update the offset of the plus.
  if (GET_CODE (old_sym) != SYMBOL_REF && GET_CODE (old_sym) == CONST &&
      GET_CODE (XEXP (old_sym, 0)) == PLUS)
  {
    HOST_WIDE_INT old_off = INTVAL (XEXP (XEXP (old_sym, 0), 1));
    XEXP (XEXP (old_sym, 0), 1) = GEN_INT(old_off + offset);
    new_sym = old_sym;
  }
  else
  {
    machine_mode mode = GET_MODE (old_sym);
    rtx plus = gen_rtx_PLUS(mode, old_sym, GEN_INT(offset));
    new_sym =  gen_rtx_CONST(mode, plus);
  }

  // update hi and lo symbol
  XEXP (SET_SRC (PATTERN (hi)), 0) = new_sym;
  XEXP (SET_SRC (PATTERN (lo)), 1) = new_sym;
}

/*
mainly deal with access the struct member varival which not the first.
Update the sym with mem's addr offset.
example as:
struct bin_info_s {
  int reg_size;
  int slab_size;
};
typedef struct bin_info_s bin_info_t;
extern bin_info_t bin_infos[100];
int  __attribute__((noinline)) test_gp(int i) {
  return bin_infos[i].slab_size;
}

Pattern Transform:
(set (reg/f:DI hi_dst)
     (high:DI (symbol_ref:DI ("bin_infos"))))
(set (reg/f:DI lo_dst)
     (lo_sum:DI (reg/f:DI hi_dst)
                (symbol_ref:DI ("bin_infos"))))
(set (reg/f:DI plus_dst)
     (plus:DI (reg/f:DI lo_dst) (reg:DI 140)))
(set (reg/i:DI 10 a0)
     (zero_extend:DI (mem:QI (plus:DI (reg/f:DI plus_dst) (const_int mem_off [0x4])))))

------ Transform --------

(set (reg/f:DI hi_dst)
     (high:DI (const:DI (plus:DI (symbol_ref:DI ("bin_infos"))
                                 (const_int mem_off)))))
(set (reg/f:DI lo_dst)
     (lo_sum:DI (reg/f:DI hi_dst)
                (const:DI (plus:DI (symbol_ref:DI ("bin_infos"))
                                   (const_int mem_off)))))
(set (reg/f:DI plus_dst)
     (plus:DI (reg/f:DI hi_dst) (reg:DI plus_src1)))
(set (reg/i:DI 10 a0)
    (zero_extend:DI (mem:QI (plus:DI (reg/f:DI plus_dst) (const_int mem_off)))))
*/                        
void pass_fold_gp::merge_mem_offset_into_symbol (rtx_insn *&hi,
                                                 rtx_insn *&lo,
                                                 rtx_insn *mem) {
  rtx mem_addr = getMemAddrAndOffset (mem);
  // if mem_off is zero, we don't need to update the symbol, just return. 
  if (REG_P(mem_addr))
    return;

  // mem(plus reg/f:DI src1, (const_int mem_off))
  update_symbol_offset (hi, lo, INTVAL(XEXP (mem_addr, 1)));
}

/*
Example as:
extern long long sym[10];
long long __attribute__((noinline)) foo(int i) {
  return sym[i + 3];
}

(set (reg/f:DI 138)
     (high:DI (symbol_ref:DI ("sym"))))
(set (reg/f:DI 139)
     (lo_sum:DI (reg/f:DI 138)
                (symbol_ref:DI ("sym"))))
(set (reg:DI 141)
     (sign_extend:DI (plus:SI (subreg:SI (reg:DI 146) 0)
                              (const_int addi_offset))))
(set (reg/f:DI 144)
     (plus:DI (ashift:DI (reg:DI 141) (const_int ashift_num [0x3]))
                         (reg/f:DI 139)))
(set (reg/i:DI 10 a0)
     (mem:DI (reg/f:DI 144) [2 sym[_1]+0 S8 A64]))

------ Transform -------

(set (reg/f:DI 138)
     (high:DI (const:DI (plus:DI (symbol_ref:DI ("sym"))
                                 (const_int (addi_offset << ashift_num))))))
(set (reg/f:DI 139)
     (lo_sum:DI (reg/f:DI 138)
     (const:DI (plus:DI (symbol_ref:DI ("sym"))
                        (const_int (addi_offset << ashift_num))))))
(set (reg/f:DI 144)
     (plus:DI (ashift:DI (reg:DI 146) (const_int ashift_num))
                         (reg/f:DI 139)))
(set (reg/i:DI 10 a0) (mem:DI (reg/f:DI 144) [2 sym[_1]+0 S8 A64]))
*/
void pass_fold_gp::remove_addi_and_merge_addioff (rtx_insn *&hi_insn,
    rtx_insn *&lo_insn, rtx_insn *&add_insn) {
  rtx add_src = SET_SRC (PATTERN (add_insn));
  // only add Op0 is LO_Dest, other is Op1 is LO_Dest
  rtx addi_exp = XEXP (add_src, 0) == SET_DEST (PATTERN (lo_insn)) ?
            XEXP (add_src, 1) : XEXP (add_src, 0);
  HOST_WIDE_INT shift_num = 0;
  rtx_insn *def_insn = NULL;
  df_ref def;
  bool add_ashift_sep = false;

  // plus pattern 1: (plus:DI (reg/f:DI x) (reg:DI y))
  if (GET_CODE (addi_exp) == REG)
  {
    def = DF_REG_DEF_CHAIN (REGNO (addi_exp));
    def_insn = DF_REF_INSN (def);
    // When Target not support zba && split the shift and plus insn,
    // we need update the ashift src'0. Otherwise only deal with the plus
    // 1.zba not enable
    // (set (reg:DI shift_dst)
    //      (ashift:DI (reg:DI x)
    //                 (const_int shift_num)))
    // (set (reg/f:DI plus_dst)
    //      (plus:DI (reg/f:DI  lo_dst)
    //               (reg:DI shift_dst)))
    // 2.zba enable
    // (set (reg/f:DI plus_dst)
    //      (plus:DI (ashift:DI (reg:DI shift_src]) (const_int shift_num))
    //               (reg/f:DI lo_dst)))
    if (def_insn && GET_CODE (PATTERN (def_insn)) == SET &&
        GET_CODE (SET_SRC (PATTERN (def_insn))) == ASHIFT)
    {
        add_src = SET_SRC (PATTERN (def_insn));
        shift_num = INTVAL (XEXP (SET_SRC (PATTERN (def_insn)), 1));
        def = DF_REG_DEF_CHAIN (REGNO (XEXP (SET_SRC (PATTERN (def_insn)), 0)));
        add_ashift_sep = true;
    }
  }
  // plus pattern 2: (plus:DI (ashift:DI (reg:DI x) (const_int c [0xx]))
  else if (GET_CODE (addi_exp) == ASHIFT)
  {
    shift_num = INTVAL (XEXP (addi_exp, 1));
    def = DF_REG_DEF_CHAIN (REGNO (XEXP (addi_exp, 0)));
  }
  // plus pattern 3: (plus:DI (zero_extend:DI (subreg:SI (reg:DI x) 0))
  else if (GET_CODE (addi_exp) == ZERO_EXTEND && GET_CODE (XEXP (addi_exp, 0)) == SUBREG)
  {
    def = DF_REG_DEF_CHAIN (REGNO (XEXP (XEXP (addi_exp, 0), 0)));
  }
  // plus pattern 4: (plus:DI (and:DI (ashift:DI (reg:DI x) (const_int c [0xxx]))
  else if (GET_CODE (addi_exp) == AND)
  {
    rtx ashift = XEXP (addi_exp, 0);
    if (GET_CODE (ashift) == ASHIFT && GET_CODE (XEXP (ashift, 0)) == REG)
    {
      shift_num = INTVAL (XEXP (ashift, 1));
      def = DF_REG_DEF_CHAIN (REGNO (XEXP (ashift, 0)));
    }
  }

  if (def)
  {
    def_insn = DF_REF_INSN (def);
    rtx def_pat = PATTERN (def_insn);
    rtx def_src = SET_SRC (def_pat);
    rtx def_dst = SET_DEST (def_pat);
    rtx_insn *def_insn_use = NULL;
    // Find addi and only oneUse in add insn
    if (!hasOneUse(def_insn, def_dst, def_insn_use))
      return;

    machine_mode mode = GET_MODE(def_dst);
    if (GET_CODE (def_src) == SIGN_EXTEND && GET_CODE (XEXP (def_src, 0)) == PLUS &&
        GET_CODE (XEXP (XEXP (def_src, 0), 1)) == CONST_INT) {
      HOST_WIDE_INT off = INTVAL (XEXP (XEXP (def_src, 0), 1)) << shift_num;
      rtx addi_src = XEXP (XEXP (XEXP (def_src, 0), 0), 0);
      // FIXME: pr68619-2.c will failed
      if (!SUBREG_P (XEXP (XEXP (def_src, 0), 0)))
        return;
  
      if (SMALL_OPERAND (off)) {
        // update the hi/lo symbol with the offset, update the add src reg by addi src reg, and remove the addi insn
        update_symbol_offset (hi_insn, lo_insn, off);
        if (add_ashift_sep) {
          XEXP (add_src, 0) = addi_src;
        } else {
          if (GET_CODE (addi_exp) == ASHIFT)
            XEXP (addi_exp, 0) = addi_src;
          else if (GET_CODE (addi_exp) == AND || GET_CODE (addi_exp) == ZERO_EXTEND)
            XEXP (XEXP (addi_exp, 0), 0) = addi_src;
          else if (addi_exp == XEXP (add_src, 0))
            XEXP (add_src, 0) = addi_src;
          else if (addi_exp == XEXP (add_src, 1))
            XEXP (add_src, 1) = addi_src;
        }
        // Remove the addi or ashift insn and update the rescan list
        delete_insn(def_insn);
        df_insn_rescan(add_insn);
      }
    }
  }
}

static bool
is_shxadd (rtx shift_amount)
{
  if (GET_CODE (shift_amount) != CONST_INT)
    return false;

  HOST_WIDE_INT val = INTVAL (shift_amount);
  return val == 1 || val == 2 || val == 3;
}

static bool validate_plus_pattern (rtx add_src) {
  if (GET_CODE (add_src) != PLUS)
    return false;

  rtx op0 = XEXP (add_src, 0);
  rtx op1 = XEXP (add_src, 1);

  if (GET_CODE (op1) != REG)
    return false;

  if (GET_CODE (op0) == REG)
    return true;

  if (GET_CODE (op0) == ASHIFT)
  {
    rtx asfhift_op0 = XEXP (op0, 0);
    rtx asfhift_amount = XEXP (op0, 1);
    return (GET_CODE (asfhift_op0) == REG &&
            is_shxadd (asfhift_amount));
  }

  if (GET_CODE (op0) == ZERO_EXTEND && GET_CODE (XEXP (op0, 0)) == SUBREG)
    return true;

  if (GET_CODE (op0) == AND)
  {
    rtx ashift = XEXP (op0, 0);

    return GET_CODE (ashift) == ASHIFT && GET_CODE (XEXP (ashift, 0)) == REG &&
           is_shxadd (XEXP (ashift, 1));
  }

  return false;
}

/*
Non-constant addressing of global array subscripts, which can be
increase the optimization scenarios of gp-relax

C example as:
extern char arr[42];
char foo(int i) {
  return arr[i];
}

Insn Pattern as:
(set (reg/f:DI 137)
     (high:DI (symbol_ref:DI ("sym"))))
(set (reg/f:DI 138)
     (lo_sum:DI (reg/f:DI 137) (symbol_ref:DI ("sym"))))
(set (reg/f:DI 139)
     (plus:DI (reg/f:DI 138) (reg:DI 143)))
(set (reg/i:DI 10 a0)
     (zero_extend:DI (mem:QI (reg/f:DI 139)
*/
bool
pass_fold_gp::foldGPIntoMemoryOps(rtx_insn *lo, rtx_insn *&add, rtx_insn *&mem) {
  rtx lo_set = single_set (lo);
  if (lo_set == NULL_RTX)
    return false;

  if (!hasOneUse(lo, SET_DEST (lo_set), add))
    return false;

  if (GET_CODE (PATTERN (add)) != SET)
    return false;

  // Support Plus Pattern:
  // 1. (plus:DI (reg/f:DI x) (reg:DI y))
  // 2. (plus:DI (ashift:DI (reg:DI x) (const_int c [0xx]))
  //             (reg/f:DI y)) && c is 1/2/3
  // 3. (plus:DI (zero_extend:DI (subreg:SI (reg:DI x) 0))
  //             (reg/f:DI y))
  // 4. (plus:DI (and:DI (ashift:DI (reg:DI x) (const_int c [0xxx]))
  //                     (const_int 34359738360 [0x7fffffff8]))
  //             (reg/f:DI y))) && c is 1/2/3
  rtx add_src = SET_SRC (PATTERN (add));
  rtx add_dst = SET_DEST (PATTERN (add));

  if (!validate_plus_pattern (add_src))
    return false;

  if (!hasOneUse (add,  SET_DEST (PATTERN (add)), mem))
    return false;

  if (GET_CODE (PATTERN (mem)) != SET)
    return false;

  rtx mem_dst = SET_DEST (PATTERN (mem));
  rtx mem_src = SET_SRC (PATTERN (mem));

  // Support Mem Pattern as:
  // 1. (set (mem:SI (reg/f:DI mem_addr)))
  // 2. (set (reg/i:DI 10 a0) (mem:DI (reg/f:DI mem_addr)))
  // 3. (set (reg/i:DI 10 a0) (zero_extend:DI (mem:QI (reg/f:DI mem_addr))))
  // 4. (set (reg/i:DI 10 a0) (sign_extend:DI (mem:SI (reg/f:DI mem_addr))))
  if (!MEM_P (mem_dst) && !MEM_P (mem_src) && !((GET_CODE (mem_src) == ZERO_EXTEND ||
      GET_CODE (mem_src) == SIGN_EXTEND) && MEM_P (XEXP (mem_src, 0))))
    return false;

  // mem(reg/f:DI mem_addr) or mem(plus:DI (reg/f:DI mem_addr) (const_int mem_offset)), so
  // mem_addr maybe plus or reg, we need get the real reg for checking.
  // mem_addr must be the same as add_dst, and can't be the frame pointer.
  rtx mem_addr = getMemAddrAndOffset (mem);
  rtx mem_reg = GET_CODE (mem_addr) == PLUS ? XEXP (mem_addr, 0) : mem_addr;

  if (mem_reg != add_dst || REGNO(mem_reg) == FRAME_POINTER_REGNUM)
    return false;

  // Remove the vector mode, which is not supported by gp-relax currently, and may cause some issues like non-canonical expression.
  machine_mode mem_mode;
  if (MEM_P (mem_dst))
    mem_mode = GET_MODE (mem_dst);

  else if (MEM_P (mem_src))
    mem_mode = GET_MODE (mem_src);

  else if ((GET_CODE (mem_src) == ZERO_EXTEND ||
      GET_CODE (mem_src) == SIGN_EXTEND) && MEM_P (XEXP (mem_src, 0)))
    mem_mode = GET_MODE (XEXP (mem_src, 0));

  if (VECTOR_MODE_P(mem_mode))
    return false;

  return true;
}

void pass_fold_gp::analyze_and_transform (rtx_insn *hi, rtx_insn *lo, rtx_insn *add, rtx_insn *mem) {
  if (!detectFoldable(hi, lo))
    return;

  if (foldGPIntoMemoryOps(lo, add, mem)) {
    merge_mem_offset_into_symbol (hi, lo, mem);
    remove_addi_and_merge_addioff(hi, lo, add);
    targetm.gprel_sym_emit(hi, lo, add, mem);
  }
}

unsigned int
pass_fold_gp::execute (function *fn)
{
  basic_block bb;
  rtx_insn *insn;
  FOR_ALL_BB_FN (bb, fn)
  {
    FOR_BB_INSNS (bb, insn)
      analyze_and_transform(insn, NULL, NULL, NULL);
  }

  return 0;
}

} // anon namespace

rtl_opt_pass *
make_pass_fold_gp (gcc::context *ctxt)
{
  return new pass_fold_gp (ctxt);
}
