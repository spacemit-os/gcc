/* { dg-do compile } */
/* { dg-skip-if "" { *-*-* } { "-O0" "-Os" } } */
/* { dg-options "-march=rv64gc_zbb_zba -mabi=lp64d" { target { rv64 } } } */

// struct
#include <stdint.h>

struct bin_info_s {
  int  reg_size;
  int slab_size;
  uint32_t  nregs[10];
  uint32_t  n_shards;
};

typedef struct bin_info_s bin_info_t;
extern bin_info_t bin_infos[100];
int __attribute__((noinline)) struct_ld (int i) {
  return bin_infos[i].slab_size;
}

int __attribute__((noinline)) struct_ld_uindex (unsigned int i) {
  return bin_infos[i].slab_size;
}

int __attribute__((noinline)) struct_array_const_ld (int i) {
  return bin_infos[i].nregs[2];
}

int __attribute__((noinline)) struct_array_const_ld_uindex (unsigned int i) {
  return bin_infos[i].nregs[2];
}

int __attribute__((noinline)) struct_array_index_ld (int i) {
  return bin_infos[i].nregs[i];
}

int __attribute__((noinline)) struct_array_index_ld_uindex (unsigned int i) {
  return bin_infos[i].nregs[i];
}

int __attribute__((noinline)) struct_array_index_off_ld (int i) {
  return bin_infos[i].nregs[i+3];
}

int __attribute__((noinline)) struct_array_index_off_ld_uindex (unsigned int i) {
  return bin_infos[i].nregs[i+3];
}

void __attribute__((noinline)) struct_st (int i) {
  bin_infos[i].slab_size = 10;
}

void __attribute__((noinline)) struct_st_uindex (unsigned int i) {
  bin_infos[i].slab_size = 10;
}

void __attribute__((noinline)) struct_array_const_st (int i) {
  bin_infos[i].nregs[2] = 10;
}

void __attribute__((noinline)) struct_array_const_st_uindex (unsigned  int i) {
  bin_infos[i].nregs[2] = 10;
}

void __attribute__((noinline)) struct_array_index_st (int i) {
  bin_infos[i].nregs[i] = 10;
}

void __attribute__((noinline)) struct_array_index_st_uindex (unsigned int i) {
  bin_infos[i].nregs[i] = 10;
}

void __attribute__((noinline)) struct_array_index_off_st (int i) {
  bin_infos[i].nregs[i+3] = 10;
}

void __attribute__((noinline)) struct_array_index_off_st_uindex (unsigned int i ) {
  bin_infos[i].nregs[i+3] = 10;
}

/* { dg-final { scan-assembler-times "\\%gprel_shxadd\\(bin_infos\\+4\\)" 4 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(bin_infos\\+4\\)" 4 } } */
/* { dg-final { scan-assembler-times "\\%gprel_shxadd\\(bin_infos\\+8\\)" 8 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(bin_infos\\+8\\)" 8 } } */
/* { dg-final { scan-assembler-times "\\%gprel_shxadd\\(bin_infos\\+16\\)" 4 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(bin_infos\\+16\\)" 4 } } */
/* { dg-final { scan-assembler-not "addi\t\[a-x0-9\]+,\[a-x0-9\]+,\[0-9\]+" } } */