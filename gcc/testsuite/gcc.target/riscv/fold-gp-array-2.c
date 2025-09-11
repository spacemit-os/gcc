/* { dg-do compile } */
/* { dg-skip-if "" { *-*-* } { "-O0" } } */
/* { dg-options "-march=rv64gc_zba -mabi=lp64d" } */
 
extern char arr1[100];
extern short arr2[100];
extern int arr3[100];
extern long long arr4[100];
extern float arr5[100];
extern double arr6[100];

char __attribute__((noinline)) ld_char(int i)
{
  return arr1[i];
}

char __attribute__((noinline)) ld_uchar(unsigned int i)
{
  return arr1[i];
}

short __attribute__((noinline)) ld_short(int i)
{
  return arr2[i];
}

short __attribute__((noinline)) ld_ushort(unsigned int i)
{
  return arr2[i];
}

int __attribute__((noinline)) ld_int(int i)
{
  return arr3[i];
}

int __attribute__((noinline)) ld_uint(unsigned int i)
{
  return arr3[i];
}

long long __attribute__((noinline)) ld_long(int i)
{
  return arr4[i];
}

long long __attribute__((noinline)) ld_ulong(unsigned int i)
{
  return arr4[i];
}

float __attribute__((noinline)) ld_float(int i)
{
  return arr5[i];
}

double __attribute__((noinline)) ld_double(int i)
{
  return arr6[i];
}

void __attribute__((noinline)) st_char(int i)
{
  arr1[i] = 30;
}

void __attribute__((noinline)) st_uchar(unsigned int i)
{
  arr1[i] = 30;
}

void __attribute__((noinline)) st_short(int i)
{
  arr2[i] = 30;
}

void __attribute__((noinline)) st_ushort(unsigned int i)
{
  arr2[i] = 30;
}

void __attribute__((noinline)) st_int(int i)
{
  arr3[i] = 30;
}

void __attribute__((noinline)) st_uint(unsigned int i)
{
  arr3[i] = 30;
}

void __attribute__((noinline)) st_long(int i)
{
  arr4[i] = 30;
}

void __attribute__((noinline)) st_ulong(unsigned int i)
{
  arr4[i] = 30;
}

void __attribute__((noinline)) st_float(int i)
{
  arr5[i] = 30.0f;
}

void __attribute__((noinline)) st_double(int i)
{
  arr6[i] = 30.0;
}

/* { dg-final { scan-assembler-times "\\%gprel_add\\(arr1\\)" 4 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(arr1\\)" 4 } } */
/* { dg-final { scan-assembler-times "\\%gprel_shxadd\\(arr2\\)" 4 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(arr2\\)" 4 } } */
/* { dg-final { scan-assembler-times "\\%gprel_shxadd\\(arr3\\)" 4 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(arr3\\)" 4 } } */
/* { dg-final { scan-assembler-times "\\%gprel_shxadd\\(arr4\\)" 4 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(arr4\\)" 4 } } */
/* { dg-final { scan-assembler-times "\\%gprel_shxadd\\(arr5\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(arr5\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_shxadd\\(arr6\\)" 2 } } */
/* { dg-final { scan-assembler-times "\\%gprel_lo\\(arr6\\)" 2 } } */
/* { dg-final { scan-assembler-times "add\\.uw\t\[^\n\]*\\%gprel_add\\(arr1\\)" 2 } } */
/* { dg-final { scan-assembler-times "sh1add\\.uw\t\[^\n\]*\\%gprel_shxadd\\(arr2\\)" 2 } } */
/* { dg-final { scan-assembler-times "sh2add\\.uw\t\[^\n\]*\\%gprel_shxadd\\(arr3\\)" 2 } } */
/* { dg-final { scan-assembler-times "sh3add\\.uw\t\[^\n\]*\\%gprel_shxadd\\(arr4\\)" 2 } } */
/* { dg-final { scan-assembler-not "addi\t\[a-x0-9\]+,\[a-x0-9\]+,\[0-9\]+" } } */