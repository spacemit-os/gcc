/* { dg-do compile } */
/* { dg-skip-if "" { *-*-* } { "-O0" } } */
/* { dg-options "-march=rv64gc -mabi=lp64d" } */
 
char arr1[100];
short arr2[100];
int arr3[100];
long long arr4[100];
float arr5[100];
double arr6[100];

char __attribute__((noinline)) ld_char(int i)
{
  return arr1[i+3];
}

char __attribute__((noinline)) ld_uchar(unsigned int i)
{
  return arr1[i+3];
}

short __attribute__((noinline)) ld_short(int i)
{
  return arr2[i+3];
}

short __attribute__((noinline)) ld_ushort(unsigned int i)
{
  return arr2[i+3];
}

int __attribute__((noinline)) ld_int(int i)
{
  return arr3[i+3];
}

int __attribute__((noinline)) ld_uint(unsigned int i)
{
  return arr3[i+3];
}

long long __attribute__((noinline)) ld_long(int i)
{
  return arr4[i+3];
}

long long __attribute__((noinline)) ld_ulong(unsigned int i)
{
  return arr4[i+3];
}

float __attribute__((noinline)) ld_float(int i)
{
  return arr5[i+3];
}

double __attribute__((noinline)) ld_double(int i)
{
  return arr6[i+3];
}

void __attribute__((noinline)) st_char(int i)
{
  arr1[i+3] = 30;
}

void __attribute__((noinline)) st_uchar(unsigned int i)
{
  arr1[i+3] = 30;
}

void __attribute__((noinline)) st_short(int i)
{
  arr2[i+3] = 30;
}

void __attribute__((noinline)) st_ushort(unsigned int i)
{
  arr2[i+3] = 30;
}

void __attribute__((noinline)) st_int(int i)
{
  arr3[i+3] = 30;
}

void __attribute__((noinline)) st_uint(unsigned int i)
{
  arr3[i+3] = 30;
}

void __attribute__((noinline)) st_long(int i)
{
  arr4[i+3] = 30;
}

void __attribute__((noinline)) st_ulong(unsigned int i)
{
  arr4[i+3] = 30;
}

void __attribute__((noinline)) st_float(int i)
{
  arr5[i+3] = 30.0f;
}

void __attribute__((noinline)) st_double(int i)
{
  arr6[i+3] = 30.0;
}

/* { dg-final { scan-assembler-times "\\%gprel_add\\(\\.LANCHOR0\\+3\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(\\.LANCHOR0\\+3\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_add\\(\\.LANCHOR0\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(\\.LANCHOR0\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_add\\(\\.LANCHOR0\\+110\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(\\.LANCHOR0\\+110\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_add\\(\\.LANCHOR0\\+104\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(\\.LANCHOR0\\+104\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_add\\(\\.LANCHOR0\\+316\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(\\.LANCHOR0\\+316\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_add\\(\\.LANCHOR0\\+304\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(\\.LANCHOR0\\+304\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_add\\(\\.LANCHOR0\\+728\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(\\.LANCHOR0\\+728\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_add\\(\\.LANCHOR0\\+704\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(\\.LANCHOR0\\+704\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_add\\(\\.LANCHOR0\\+1516\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(\\.LANCHOR0\\+1516\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_add\\(\\.LANCHOR0\\+1928\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(\\.LANCHOR0\\+1928\\)" 2 } } */
/* { dg-final { scan-assembler-not "sh\[1-3\]add\t" } } */
/* { dg-final { scan-assembler-not "sh\[1-3\].uw\t" } } */
/* { dg-final { scan-assembler-not "add.uw\t" } } */
/* { dg-final { scan-assembler-not "addi\t\[a-x0-9\]+,\[a-x0-9\]+,\[0-9\]+" } } */