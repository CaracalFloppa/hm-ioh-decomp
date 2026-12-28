# Boundary audit: lib/msl

The divide sites of the library sources under `src/lib/msl/`. Library code is attributed vendor source: it gets verdicts and notes, never a code change. A library's page lists the divide class only (a divide by zero is what the game's data or a mod can reach through a library call). Each row's verdict is the reviewer's: `safe:` and why the divisor is never 0, or `bug:` and what goes wrong (the bug is then an entry of evidence/library_bugs.toml, in docs/bugs.md). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (what reaches it is never 0) or `callers` (no caller passes 0, or nothing in IoH's link calls it); each `data` / `callers` one is an invariant in [libraries.md](../../systems/libraries.md)'s "For modders" section.

## `src/lib/msl/ansi_fp.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `__dec2num` | divide | `if (exponent < 0) first_guess /= pow(5.0, -exponent)` | by pow 5.0 exponent | safe: guarded: pow(5.0, -exponent) with exponent < 0 is at least 5, never 0 (and a float divide does not trap) |
| `__num2dec` | divide | `x /= f` | by f | safe: guarded: f starts at 1.0 and is only multiplied by powers of ten from the bit_values table, so it is at least 1 |
| `__dec2num` | divide | `x /= f` | by f | safe: guarded: f is 1.0 or a product of the positive powers of ten in bit_values, at least 1 |
| `__dec2num` | divide | `else x /= f` | by f | safe: guarded: f is 1.0 or a product of the positive powers of ten in bit_values, at least 1 |
| `__dec2num` | divide | `if (x > DBL_MAX / f) return(sgn ? -Inf : Inf)` | by f | safe: guarded: f is 1.0 or a product of the positive powers of ten in bit_values, at least 1 |

## `src/lib/msl/arith.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `div` | divide | `value.quot = (numerator / denominator) * (n_sign * d_sign)` | by denominator | safe: callers: div is dead-stripped from IoH's link: no code in the ROM |
| `ldiv` | divide | `value.quot = (numerator / denominator) * (n_sign * d_sign)` | by denominator | safe: callers: ldiv is dead-stripped from IoH's link: no code in the ROM |
| `lldiv` | divide | `value.quot = (numerator / denominator) * (n_sign * d_sign)` | by denominator | safe: callers: lldiv is dead-stripped from IoH's link: no code in the ROM |
| `__msl_mul` | divide | `if (_x > INT_MAX / y) return(0)` | by y | safe: callers: __msl_mul is dead-stripped from IoH's link: no code in the ROM |
| `__msl_lmul` | divide | `if (_x > LONG_MAX / y) return(0)` | by y | safe: callers: __msl_lmul is dead-stripped from IoH's link: no code in the ROM |
| `__llmul` | divide | `if (_x > LLONG_MAX / y) return(0)` | by y | safe: callers: __llmul is dead-stripped from IoH's link: no code in the ROM |
| `__msl_div` | divide | `q = (x / y) * q_sign` | by y | safe: callers: __msl_div is dead-stripped from IoH's link: no code in the ROM |
| `__msl_ldiv` | divide | `q = (x / y) * q_sign` | by y | safe: callers: __msl_ldiv is dead-stripped from IoH's link: no code in the ROM |
| `__lldiv` | divide | `q = (x / y) * q_sign` | by y | safe: callers: __lldiv is dead-stripped from IoH's link: no code in the ROM |
| `__msl_mod` | divide | `q = (x / y) * q_sign` | by y | safe: callers: __msl_mod is dead-stripped from IoH's link: no code in the ROM |
| `__msl_lmod` | divide | `q = (x / y) * q_sign` | by y | safe: callers: __msl_lmod is dead-stripped from IoH's link: no code in the ROM |
| `__llmod` | divide | `q = (x / y) * q_sign` | by y | safe: callers: __llmod is dead-stripped from IoH's link: no code in the ROM |

## `src/lib/msl/direct_io.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `__fread` | divide | `return(bytes_read / memb_size)` | by memb_size | safe: guarded: __fread returns 0 first when memb_size * num_memb is 0, so memb_size is not 0 here |
| `__fwrite` | divide | `return(bytes_written / memb_size)` | by memb_size | safe: guarded: __fwrite returns 0 first when memb_size * num_memb is 0, so memb_size is not 0 here |

## `src/lib/msl/e_pow.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `__ieee754_pow` | divide | `if(hy<0) return one/x` | by x | safe: guarded: y is +-1 here; x = +-0 gives +-inf, pow(+-0, -1)'s IEEE result, as fdlibm intends (the soft-float divide does not trap); the ROM's callers (ansi_fp.c, locale.cpp) pass x 5 or 10 |
| `__ieee754_pow` | divide | `if(hy<0) z = one/z` | by z | safe: guarded: z is \|x\| for x +-0, +-inf or +-1 only; x = +-0 with y < 0 gives inf, pow's IEEE result, as fdlibm intends (the soft-float divide does not trap) |
| `__ieee754_pow` | divide | `z = (z-z)/(z-z)` | by z z | safe: guarded: 0 / 0 on purpose: (-1) to a non-integer power is NaN, and this divide makes the NaN (the soft-float divide does not trap) |
| `__ieee754_pow` | divide | `v = one/(ax+bp[k])` | by ax bp k | safe: guarded: ax is \|x\|'s mantissa with the exponent 0x3ff, in [1, sqrt(3)) with bp[k] 1.0 (below sqrt(3/2)) or 1.5; from sqrt(3) up the exponent drops by one, so ax is in [sqrt(3)/2, 1) with bp[0] 1.0: the divisor is at least 1 + sqrt(3)/2, above 1.8 |
| `__ieee754_pow` | divide | `r = (z*t1)/(t1-two)-(w+z*w)` | by t1 two | safe: guarded: z is y * log2(x) less its integer part n (\|z\| about 1/2 at most), and t1 = z - t * P(t) stays near z, so t1 - 2 is below -1 |

## `src/lib/msl/extras.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ultoa` | divide | `int CurDigit = theNum % radix` | by radix | safe: callers: ultoa is dead-stripped from IoH's link: no code in the ROM |
| `ultoa` | divide | `theNum /= radix` | by radix | safe: callers: ultoa is dead-stripped from IoH's link: no code in the ROM |
| `itow` | divide | `int CurDigit = theUNum % radix` | by radix | safe: callers: itow is dead-stripped from IoH's link: no code in the ROM |
| `itow` | divide | `theUNum /= radix` | by radix | safe: callers: itow is dead-stripped from IoH's link: no code in the ROM |

## `src/lib/msl/file_io.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `__msl_itoa` | divide | `int CurDigit = theUNum % radix` | by radix | safe: callers: itoa's radix; every caller in IoH passes 10 (ShopMain, ShopMainMenu, MessageManager, MsgTalk, dwc_ranksession) |
| `__msl_itoa` | divide | `theUNum /= radix` | by radix | safe: callers: itoa's radix; every caller in IoH passes 10 (ShopMain, ShopMainMenu, MessageManager, MsgTalk, dwc_ranksession) |

## `src/lib/msl/locale.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `_BCD::to_long_double` | divide | `if (exponent < 0) first_guess /= pow(5.L, -exponent)` | by pow 5.L exponent | safe: guarded: pow(5.L, -exponent) with exponent < 0 is at least 5, never 0 |

## `src/lib/msl/math_sun.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `remquo` | divide | `*quo = (int)(x / y)` | by y | safe: callers: remquo is dead-stripped from IoH's link: no code in the ROM |
| `remquo` | divide | `fracpart = fabs((x / y) - *quo)` | by y | safe: callers: remquo is dead-stripped from IoH's link: no code in the ROM |
| `remquof` | divide | `*quo = (int)(x / y)` | by y | safe: callers: remquof is dead-stripped from IoH's link: no code in the ROM |
| `remquof` | divide | `fracpart = fabs((x / y) - *quo)` | by y | safe: callers: remquof is dead-stripped from IoH's link: no code in the ROM |
| `remquol` | divide | `*quo = (int)(x / y)` | by y | safe: callers: remquol is dead-stripped from IoH's link: no code in the ROM |
| `remquol` | divide | `fracpart = fabs((x / y) - *quo)` | by y | safe: callers: remquol is dead-stripped from IoH's link: no code in the ROM |

## `src/lib/msl/printf.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `long2str` | divide | `n = unsigned_num % base` | by base | safe: guarded: base is set by the conversion switch above (d / i / u 10, o 8, x / X 16); printf calls long2str only for those conversions and for a hex float's exponent (exp_format, 'd') |
| `long2str` | divide | `unsigned_num /= base` | by base | safe: guarded: base is set by the conversion switch above (d / i / u 10, o 8, x / X 16); printf calls long2str only for those conversions and for a hex float's exponent (exp_format, 'd') |
| `longlong2str` | divide | `n = unsigned_num % base` | by base | safe: guarded: base is set by the conversion switch above (d / i / u 10, o 8, x / X 16); printf calls longlong2str only for those conversions |
| `longlong2str` | divide | `unsigned_num /= base` | by base | safe: guarded: base is set by the conversion switch above (d / i / u 10, o 8, x / X 16); printf calls longlong2str only for those conversions |

