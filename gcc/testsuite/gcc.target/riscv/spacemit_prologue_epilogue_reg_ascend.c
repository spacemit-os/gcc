/* { dg-do compile } */
/* { dg-options "-mcpu=spacemit-x60" } */
/* { dg-skip-if "" { *-*-* } {"-O3" "-Os" "-O1" "-O0" "-Og" "-Oz" "-flto"} } */

double a[32];
int b[32];

double call1(double, double, double, double);
double call2(double, double, double, double);

int call3(int, int, int, int);
int call4(int, int, int, int);

void test(int *in1, int *in2, double *fin1, double *fin2) {
  double t0 = a[15] - a[0];
  double t1 = a[14] - a[1];
  double t2 = a[13] - a[2];
  double t3 = a[12] - a[3];

  double i0 = b[15] - b[0];
  double i1 = b[14] - b[1];
  double i2 = b[13] - b[2];
  double i3 = b[12] - b[3];

  t0 += call1(t0, t1, t2, t3);
  t1 += call2(t0, t1, t2, t3);
  *fin1 = t0;
  *fin2 = t1;

  i0 += call3(i0, i1, i2, i3);
  i1 += call4(i0, i1, i2, i3);
  *in1 = i0;
  *in2 = i1;
}
