;; Scheduling pipeline description for Spacemit X60 RISC-V.
;; Copyright (C) 2023 Free Software Foundation, Inc.

;; This file is part of GCC.

;; GCC is free software; you can redistribute it and/or modify it
;; under the terms of the GNU General Public License as published
;; by the Free Software Foundation; either version 3, or (at your
;; option) any later version.

;; GCC is distributed in the hope that it will be useful, but WITHOUT
;; ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
;; or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public
;; License for more details.

;; You should have received a copy of the GNU General Public License
;; along with GCC; see the file COPYING3.  If not see
;; <http://www.gnu.org/licenses/>.

(define_automaton "spacemit_x60_alu")
(define_automaton "spacemit_x60_falu")

;; Spacemit X60 Base Core
;; 14 conceptual units of the processor:
(define_cpu_unit "spacemit_x60_alu1,spacemit_x60_alu2" "spacemit_x60_alu")
(define_cpu_unit "spacemit_x60_falu1,spacemit_x60_falu2" "spacemit_x60_falu")
(define_cpu_unit "spacemit_x60_mul" "spacemit_x60_alu")
(define_cpu_unit "spacemit_x60_div" "spacemit_x60_alu")
(define_cpu_unit "spacemit_x60_bju" "spacemit_x60_alu")
(define_cpu_unit "spacemit_x60_load" "spacemit_x60_alu")
(define_cpu_unit "spacemit_x60_fload" "spacemit_x60_falu")
(define_cpu_unit "spacemit_x60_store" "spacemit_x60_alu")
(define_cpu_unit "spacemit_x60_fstore" "spacemit_x60_falu")
(define_cpu_unit "spacemit_x60_csr" "spacemit_x60_alu")
(define_cpu_unit "spacemit_x60_fmau" "spacemit_x60_falu")
(define_cpu_unit "spacemit_x60_fdsu" "spacemit_x60_falu")
(define_cpu_unit "spacemit_x60_fspu" "spacemit_x60_falu")
(define_cpu_unit "spacemit_x60_fcvt" "spacemit_x60_falu")

(define_reservation "spacemit_x60_alu" "spacemit_x60_alu1|spacemit_x60_alu2")
(define_reservation "spacemit_x60_falu" "spacemit_x60_falu1|spacemit_x60_falu2")
(define_reservation "spacemit_x60_loadstore" "spacemit_x60_load+spacemit_x60_store")
(define_reservation "spacemit_x60_floadload" "spacemit_x60_fload+spacemit_x60_load")
(define_reservation "spacemit_x60_fstorestore" "spacemit_x60_fstore+spacemit_x60_store")

(define_insn_reservation "spacemit_x60_alu" 1
  (and (eq_attr "tune" "spacemit_x60")
        (eq_attr "type" "unknown,arith,slt,shift,logical,move,nop,bitmanip"))
   "spacemit_x60_alu")

(define_insn_reservation "spacemit_x60_falu" 3
  (and (eq_attr "tune" "spacemit_x60")
         (eq_attr "type" "fadd,fcmp"))
    "spacemit_x60_falu")

(define_insn_reservation "spacemit_x60_imul" 4
  (and (eq_attr "tune" "spacemit_x60")
         (eq_attr "type" "imul"))
    "spacemit_x60_mul")

(define_insn_reservation "spacemit_x60_idivsi" 14
  (and (eq_attr "tune" "spacemit_x60")
       (and (eq_attr "type" "idiv")
	    (eq_attr "mode" "SI")))
    "spacemit_x60_div*14")

(define_insn_reservation "spacemit_x60_idivdi" 22
  (and (eq_attr "tune" "spacemit_x60")
       (and (eq_attr "type" "idiv")
	    (eq_attr "mode" "DI")))
    "spacemit_x60_div*22")

(define_insn_reservation "spacemit_x60_bju" 2
  (and (eq_attr "tune" "spacemit_x60")
         (eq_attr "type" "jump,branch,auipc"))
    "spacemit_x60_bju")

(define_insn_reservation "spacemit_x60_load" 3
  (and (eq_attr "tune" "spacemit_x60")
         (eq_attr "type" "load"))
    "spacemit_x60_load")

(define_insn_reservation "spacemit_x60_store" 1
  (and (eq_attr "tune" "spacemit_x60")
         (eq_attr "type" "store"))
    "spacemit_x60_store")

(define_insn_reservation "spacemit_x60_csr" 0
  (and (eq_attr "tune" "spacemit_x60")
         (eq_attr "type" "trap"))
    "spacemit_x60_csr")

(define_insn_reservation "spacemit_x60_fmul_double" 4
  (and (eq_attr "tune" "spacemit_x60")
       (eq_attr "type" "fmul"))
    "spacemit_x60_fmau")

(define_insn_reservation "spacemit_x60_fmuladd_double" 5
  (and (eq_attr "tune" "spacemit_x60")
       (eq_attr "type" "fmadd"))
    "spacemit_x60_fmau")

(define_insn_reservation "spacemit_x60_fdivsqrt_double" 20
  (and (eq_attr "tune" "spacemit_x60")
       (eq_attr "type" "fdiv,fsqrt"))
    "spacemit_x60_fdsu*20")

(define_insn_reservation "spacemit_x60_fmove_double" 3
  (and (eq_attr "tune" "spacemit_x60")
       (eq_attr "type" "fmove"))
    "spacemit_x60_fspu")

(define_insn_reservation "spacemit_x60_trunc" 3
  (and (eq_attr "tune" "spacemit_x60")
         (eq_attr "type" "fcvt"))
    "spacemit_x60_fcvt")

(define_insn_reservation "spacemit_x60_atomic" 4
  (and (eq_attr "tune" "spacemit_x60")
         (eq_attr "type" "atomic"))
    "spacemit_x60_loadstore")

(define_insn_reservation "spacemit_x60_fload" 4
  (and (eq_attr "tune" "spacemit_x60")
         (eq_attr "type" "fpload"))
    "spacemit_x60_floadload")

(define_insn_reservation "spacemit_x60_fstore" 1
  (and (eq_attr "tune" "spacemit_x60")
         (eq_attr "type" "fpstore"))
    "spacemit_x60_fstorestore")