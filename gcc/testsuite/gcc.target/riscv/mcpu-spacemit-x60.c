/* { dg-do compile } */
/* { dg-skip-if "-march given" { *-*-* } { "-march=*" } } */
/* { dg-options "-mcpu=spacemit-x60" { target { rv64 } } } */
/* Spacemit X60 => rv64imafdcv_zic64b_zba_zbb_zbc_zbs_zfh_zfhmin_
 * ziccamoa_ziccif_zicclsm_ziccrse_zicsr_zifencei_zihintntl_svpbmt_
 * smepmp_sstc_sscofpmf_zicond_zicboz_zicbom_zicbop_zicntr_zihpm_
 * za64rs_zkt_svinval_svnapot_zihintpause_zbkc_zvfh_zvfhmin_zvl256b_
 * xsmtvdot
 */

#if !((__riscv_xlen == 64)		\
      && !defined(__riscv_32e)		\
      && defined(__riscv_mul)		\
      && defined(__riscv_atomic)	\
      && (__riscv_flen == 64)		\
      && defined(__riscv_compressed)	\
      && defined(__riscv_v)             \
      && defined(__riscv_zic64b)	\
      && defined(__riscv_zba)	\
      && defined(__riscv_zbb)	\
      && defined(__riscv_zbc)	\
      && defined(__riscv_zbs)	\
      && defined(__riscv_zfh)	\
      && defined(__riscv_zfhmin)	\
      && defined(__riscv_ziccamoa)	\
      && defined(__riscv_ziccif)	\
      && defined(__riscv_zicclsm)       \
      && defined(__riscv_ziccrse)       \
      && defined(__riscv_zicsr)       \
      && defined(__riscv_zifencei)       \
      && defined(__riscv_zihintntl)       \
      && defined(__riscv_svpbmt)       \
      && defined(__riscv_smepmp)       \
      && defined(__riscv_sstc)       \
      && defined(__riscv_sscofpmf)       \
      && defined(__riscv_zicond)       \
      && defined(__riscv_zicboz)       \
      && defined(__riscv_zicbom)       \
      && defined(__riscv_zicbop)       \
      && defined(__riscv_zicntr)       \
      && defined(__riscv_zihpm)       \
      && defined(__riscv_za64rs)       \
      && defined(__riscv_zkt)       \
      && defined(__riscv_svinval)       \
      && defined(__riscv_svnapot)       \
      && defined(__riscv_zihintpause)       \
      && defined(__riscv_zbkc)       \
      && defined(__riscv_zvfh)       \
      && defined(__riscv_zvfhmin)       \
      && defined(__riscv_xsmtvdot))
#error "unexpected arch"
#endif

int main()
{
  return 0;
}
