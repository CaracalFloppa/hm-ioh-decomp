#ifndef STUB_MATH_H
#define STUB_MATH_H
double sin(double); double cos(double); double tan(double);
double asin(double); double acos(double); double atan(double); double atan2(double, double);
double sqrt(double); double fabs(double); double floor(double); double ceil(double);
double pow(double, double); double fmod(double, double); double ldexp(double, int);
double frexp(double, int *); double modf(double, double *); double copysign(double, double);

/* From MSL's vendor/msl-include/math.h, which this stub shadows on the SDK include path: the constants, the f64
 * word macros and the C99 classification macros its own sources use (ansi_fp.c, s_frexp.c, s_ldexp.c). */
extern int __float_nan[];
extern int __float_huge[];
extern int __double_huge[];

#define NAN      (*(float*)__float_nan)
#define INFINITY (*(float*)__float_huge)
#define HUGE_VAL (*(double*)__double_huge)

/* f64 bit-twiddling macros */
#ifdef __BIG_ENDIAN__
    #define __HI(x) (((int*)&x)[0])
    #define __LO(x) (((int*)&x)[1])
#else
    #define __HI(x) (((int*)&x)[1])
    #define __LO(x) (((int*)&x)[0])
#endif

#define FP_NAN       1
#define FP_INFINITE  2
#define FP_ZERO      3
#define FP_NORMAL    4
#define FP_SUBNORMAL 5

int __fpclassifyd(double x);
int __signbitd(double x);

#define fpclassify(x) ((sizeof(x) == sizeof(float)) ? __fpclassifyf((float)(x)) : __fpclassifyd((double)(x)))
#define signbit(x)    ((sizeof(x) == sizeof(float)) ? __signbitf((float)(x)) : __signbitd((double)(x)))

#define isnormal(x) (fpclassify(x) == FP_NORMAL)
#define isnan(x)    (fpclassify(x) == FP_NAN)
#define isinf(x)    (fpclassify(x) == FP_INFINITE)
#define isfinite(x) (fpclassify(x) > FP_INFINITE)
#endif
