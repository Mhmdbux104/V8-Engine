// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/ieee754.h"

#include <limits>

#include "src/base/overflowing-math.h"
#include "testing/gmock-support.h"

using testing::BitEq;
using testing::IsNaN;

namespace v8 {
namespace base {
namespace ieee754 {

namespace {

double const kE = 2.718281828459045;
double const kPI = 3.141592653589793;
double const kTwo120 = 1.329227995784916e+36;
double const kInfinity = std::numeric_limits<double>::infinity();
double const kQNaN = std::numeric_limits<double>::quiet_NaN();
double const kSNaN = std::numeric_limits<double>::signaling_NaN();

#ifdef V8_USE_LIBM_LOG_POW_FUNCTIONS
static uint64_t ulp_distance(double a, double b) {
  if (a == b) return 0;

  if (std::isnan(a) && std::isnan(b)) {
    return 0;
  }

  if (std::isnan(a) || std::isnan(b)) {
    return std::numeric_limits<uint64_t>::max();
  }

  if (std::signbit(a) != std::signbit(b)) {
    return std::numeric_limits<uint64_t>::max();
  }

  union {
    double f;
    uint64_t i;
  } ua, ub;

  ua.f = a;
  ub.f = b;

  uint64_t ulp_diff = ub.i > ua.i ? (ub.i - ua.i) : (ua.i - ub.i);
  return ulp_diff;
}
#endif

}  // namespace

TEST(Ieee754, Acos) {
  EXPECT_THAT(acos(kInfinity), IsNaN());
  EXPECT_THAT(acos(-kInfinity), IsNaN());
  EXPECT_THAT(acos(kQNaN), IsNaN());
  EXPECT_THAT(acos(kSNaN), IsNaN());

  EXPECT_EQ(0.0, acos(1.0));
}

TEST(Ieee754, Acosh) {
  // Tests for acosh for exceptional values
  EXPECT_EQ(kInfinity, acosh(kInfinity));
  EXPECT_THAT(acosh(-kInfinity), IsNaN());
  EXPECT_THAT(acosh(kQNaN), IsNaN());
  EXPECT_THAT(acosh(kSNaN), IsNaN());
  EXPECT_THAT(acosh(0.9), IsNaN());

  // Test basic acosh functionality
  EXPECT_EQ(0.0, acosh(1.0));
  // acosh(1.5) = log((sqrt(5)+3)/2), case 1 < x < 2
  EXPECT_EQ(0.9624236501192069e0, acosh(1.5));
  // acosh(4) = log(sqrt(15)+4), case 2 < x < 2^28
  EXPECT_EQ(2.0634370688955608e0, acosh(4.0));
  // acosh(2^50), case 2^28 < x
  EXPECT_EQ(35.35050620855721e0, acosh(1125899906842624.0));
  // acosh(most-positive-float), no overflow
  EXPECT_EQ(710.4758600739439e0, acosh(1.7976931348623157e308));
}

TEST(Ieee754, Asin) {
  EXPECT_THAT(asin(kInfinity), IsNaN());
  EXPECT_THAT(asin(-kInfinity), IsNaN());
  EXPECT_THAT(asin(kQNaN), IsNaN());
  EXPECT_THAT(asin(kSNaN), IsNaN());

  EXPECT_THAT(asin(0.0), BitEq(0.0));
  EXPECT_THAT(asin(-0.0), BitEq(-0.0));
}

TEST(Ieee754, Asinh) {
  // Tests for asinh for exceptional values
  EXPECT_EQ(kInfinity, asinh(kInfinity));
  EXPECT_EQ(-kInfinity, asinh(-kInfinity));
  EXPECT_THAT(asin(kQNaN), IsNaN());
  EXPECT_THAT(asin(kSNaN), IsNaN());

  // Test basic asinh functionality
  EXPECT_THAT(asinh(0.0), BitEq(0.0));
  EXPECT_THAT(asinh(-0.0), BitEq(-0.0));
  // asinh(2^-29) = 2^-29, case |x| < 2^-28, where acosh(x) = x
  EXPECT_EQ(1.862645149230957e-9, asinh(1.862645149230957e-9));
  // asinh(-2^-29) = -2^-29, case |x| < 2^-28, where acosh(x) = x
  EXPECT_EQ(-1.862645149230957e-9, asinh(-1.862645149230957e-9));
  // asinh(2^-28), case 2 > |x| >= 2^-28
  EXPECT_EQ(3.725290298461914e-9, asinh(3.725290298461914e-9));
  // asinh(-2^-28), case 2 > |x| >= 2^-28
  EXPECT_EQ(-3.725290298461914e-9, asinh(-3.725290298461914e-9));
  // asinh(1), case 2 > |x| > 2^-28
  EXPECT_EQ(0.881373587019543e0, asinh(1.0));
  // asinh(-1), case 2 > |x| > 2^-28
  EXPECT_EQ(-0.881373587019543e0, asinh(-1.0));
  // asinh(5), case 2^28 > |x| > 2
  EXPECT_EQ(2.3124383412727525e0, asinh(5.0));
  // asinh(-5), case 2^28 > |x| > 2
  EXPECT_EQ(-2.3124383412727525e0, asinh(-5.0));
  // asinh(2^28), case 2^28 > |x|
  EXPECT_EQ(20.101268236238415e0, asinh(268435456.0));
  // asinh(-2^28), case 2^28 > |x|
  EXPECT_EQ(-20.101268236238415e0, asinh(-268435456.0));
  // asinh(<most-positive-float>), no overflow
  EXPECT_EQ(710.4758600739439e0, asinh(1.7976931348623157e308));
  // asinh(-<most-positive-float>), no overflow
  EXPECT_EQ(-710.4758600739439e0, asinh(-1.7976931348623157e308));
}

TEST(Ieee754, Atan) {
  EXPECT_THAT(atan(kQNaN), IsNaN());
  EXPECT_THAT(atan(kSNaN), IsNaN());
  EXPECT_THAT(atan(-0.0), BitEq(-0.0));
  EXPECT_THAT(atan(0.0), BitEq(0.0));
  EXPECT_DOUBLE_EQ(1.5707963267948966, atan(kInfinity));
  EXPECT_DOUBLE_EQ(-1.5707963267948966, atan(-kInfinity));
}

TEST(Ieee754, Atan2) {
  EXPECT_THAT(atan2(kQNaN, kQNaN), IsNaN());
  EXPECT_THAT(atan2(kQNaN, kSNaN), IsNaN());
  EXPECT_THAT(atan2(kSNaN, kQNaN), IsNaN());
  EXPECT_THAT(atan2(kSNaN, kSNaN), IsNaN());
  EXPECT_DOUBLE_EQ(0.7853981633974483, atan2(kInfinity, kInfinity));
  EXPECT_DOUBLE_EQ(2.356194490192345, atan2(kInfinity, -kInfinity));
  EXPECT_DOUBLE_EQ(-0.7853981633974483, atan2(-kInfinity, kInfinity));
  EXPECT_DOUBLE_EQ(-2.356194490192345, atan2(-kInfinity, -kInfinity));
}

TEST(Ieee754, Atanh) {
  EXPECT_THAT(atanh(kQNaN), IsNaN());
  EXPECT_THAT(atanh(kSNaN), IsNaN());
  EXPECT_THAT(atanh(kInfinity), IsNaN());
  EXPECT_EQ(kInfinity, atanh(1));
  EXPECT_EQ(-kInfinity, atanh(-1));
  EXPECT_DOUBLE_EQ(0.54930614433405478, atanh(0.5));
}

#if defined(V8_USE_LIBM_TRIG_FUNCTIONS)
TEST(Ieee754, LibmCos) {
  // Test values mentioned in the EcmaScript spec.
  EXPECT_THAT(libm_cos(kQNaN), IsNaN());
  EXPECT_THAT(libm_cos(kSNaN), IsNaN());
  EXPECT_THAT(libm_cos(kInfinity), IsNaN());
  EXPECT_THAT(libm_cos(-kInfinity), IsNaN());

  // Tests for cos for |x| < pi/4
  EXPECT_EQ(1.0, 1 / libm_cos(-0.0));
  EXPECT_EQ(1.0, 1 / libm_cos(0.0));
  // cos(x) = 1 for |x| < 2^-27
  EXPECT_EQ(1, libm_cos(2.3283064365386963e-10));
  EXPECT_EQ(1, libm_cos(-2.3283064365386963e-10));
  // Test KERNELCOS for |x| < 0.3.
  // cos(pi/20) = sqrt(sqrt(2)*sqrt(sqrt(5)+5)+4)/2^(3/2)
  EXPECT_EQ(0.9876883405951378, libm_cos(0.15707963267948966));
  // Test KERNELCOS for x ~= 0.78125
  EXPECT_EQ(0.7100335477927638, libm_cos(0.7812504768371582));
  EXPECT_EQ(0.7100338835660797, libm_cos(0.78125));
  // Test KERNELCOS for |x| > 0.3.
  // cos(pi/8) = sqrt(sqrt(2)+1)/2^(3/4)
  EXPECT_EQ(0.9238795325112867, libm_cos(0.39269908169872414));
  // Test KERNELTAN for |x| < 0.67434.
  EXPECT_EQ(0.9238795325112867, libm_cos(-0.39269908169872414));

  // Tests for cos.
  EXPECT_EQ(1, libm_cos(3.725290298461914e-9));
  // Cover different code paths in KERNELCOS.
  EXPECT_EQ(0.9689124217106447, libm_cos(0.25));
  EXPECT_EQ(0.8775825618903728, libm_cos(0.5));
  EXPECT_EQ(0.7073882691671998, libm_cos(0.785));
  // Test that cos(Math.PI/2) != 0 since Math.PI is not exact.
  EXPECT_EQ(6.123233995736766e-17, libm_cos(1.5707963267948966));
  // Test cos for various phases.
  EXPECT_EQ(0.7071067811865474, libm_cos(7.0 / 4 * kPI));
  EXPECT_EQ(0.7071067811865477, libm_cos(9.0 / 4 * kPI));
  EXPECT_EQ(-0.7071067811865467, libm_cos(11.0 / 4 * kPI));
  EXPECT_EQ(-0.7071067811865471, libm_cos(13.0 / 4 * kPI));
  EXPECT_EQ(0.9367521275331447, libm_cos(1000000.0));
  EXPECT_EQ(-3.435757038074824e-12, libm_cos(1048575.0 / 2 * kPI));

  // Test Hayne-Panek reduction.
  EXPECT_EQ(-0.9258790228548379e0, libm_cos(kTwo120));
  EXPECT_EQ(-0.9258790228548379e0, libm_cos(-kTwo120));
}

TEST(Ieee754, LibmSin) {
  // Test values mentioned in the EcmaScript spec.
  EXPECT_THAT(libm_sin(kQNaN), IsNaN());
  EXPECT_THAT(libm_sin(kSNaN), IsNaN());
  EXPECT_THAT(libm_sin(kInfinity), IsNaN());
  EXPECT_THAT(libm_sin(-kInfinity), IsNaN());

  // Tests for sin for |x| < pi/4
  EXPECT_EQ(-kInfinity, Divide(1.0, libm_sin(-0.0)));
  EXPECT_EQ(kInfinity, Divide(1.0, libm_sin(0.0)));
  // sin(x) = x for x < 2^-27
  EXPECT_EQ(2.3283064365386963e-10, libm_sin(2.3283064365386963e-10));
  EXPECT_EQ(-2.3283064365386963e-10, libm_sin(-2.3283064365386963e-10));
  // sin(pi/8) = sqrt(sqrt(2)-1)/2^(3/4)
  EXPECT_EQ(0.3826834323650898, libm_sin(0.39269908169872414));
  EXPECT_EQ(-0.3826834323650898, libm_sin(-0.39269908169872414));

  // Tests for sin.
  EXPECT_EQ(0.479425538604203, libm_sin(0.5));
  EXPECT_EQ(-0.479425538604203, libm_sin(-0.5));
  EXPECT_EQ(1, libm_sin(kPI / 2.0));
  EXPECT_EQ(-1, libm_sin(-kPI / 2.0));
  // Test that sin(Math.PI) != 0 since Math.PI is not exact.
  EXPECT_EQ(1.2246467991473532e-16, libm_sin(kPI));
  EXPECT_EQ(-7.047032979958965e-14, libm_sin(2200.0 * kPI));
  // Test sin for various phases.
  EXPECT_EQ(-0.7071067811865477, libm_sin(7.0 / 4.0 * kPI));
  EXPECT_EQ(0.7071067811865474, libm_sin(9.0 / 4.0 * kPI));
  EXPECT_EQ(0.7071067811865483, libm_sin(11.0 / 4.0 * kPI));
  EXPECT_EQ(-0.7071067811865479, libm_sin(13.0 / 4.0 * kPI));
  EXPECT_EQ(-3.2103381051568376e-11, libm_sin(1048576.0 / 4 * kPI));

  // Test Hayne-Panek reduction.
  EXPECT_EQ(0.377820109360752e0, libm_sin(kTwo120));
  EXPECT_EQ(-0.377820109360752e0, libm_sin(-kTwo120));
}

TEST(Ieee754, FdlibmCos) {
  // Test values mentioned in the EcmaScript spec.
  EXPECT_THAT(fdlibm_cos(kQNaN), IsNaN());
  EXPECT_THAT(fdlibm_cos(kSNaN), IsNaN());
  EXPECT_THAT(fdlibm_cos(kInfinity), IsNaN());
  EXPECT_THAT(fdlibm_cos(-kInfinity), IsNaN());

  // Tests for cos for |x| < pi/4
  EXPECT_EQ(1.0, 1 / fdlibm_cos(-0.0));
  EXPECT_EQ(1.0, 1 / fdlibm_cos(0.0));
  // cos(x) = 1 for |x| < 2^-27
  EXPECT_EQ(1, fdlibm_cos(2.3283064365386963e-10));
  EXPECT_EQ(1, fdlibm_cos(-2.3283064365386963e-10));
  // Test KERNELCOS for |x| < 0.3.
  // cos(pi/20) = sqrt(sqrt(2)*sqrt(sqrt(5)+5)+4)/2^(3/2)
  EXPECT_EQ(0.9876883405951378, fdlibm_cos(0.15707963267948966));
  // Test KERNELCOS for x ~= 0.78125
  EXPECT_EQ(0.7100335477927638, fdlibm_cos(0.7812504768371582));
  EXPECT_EQ(0.7100338835660797, fdlibm_cos(0.78125));
  // Test KERNELCOS for |x| > 0.3.
  // cos(pi/8) = sqrt(sqrt(2)+1)/2^(3/4)
  EXPECT_EQ(0.9238795325112867, fdlibm_cos(0.39269908169872414));
  // Test KERNELTAN for |x| < 0.67434.
  EXPECT_EQ(0.9238795325112867, fdlibm_cos(-0.39269908169872414));

  // Tests for cos.
  EXPECT_EQ(1, fdlibm_cos(3.725290298461914e-9));
  // Cover different code paths in KERNELCOS.
  EXPECT_EQ(0.9689124217106447, fdlibm_cos(0.25));
  EXPECT_EQ(0.8775825618903728, fdlibm_cos(0.5));
  EXPECT_EQ(0.7073882691671998, fdlibm_cos(0.785));
  // Test that cos(Math.PI/2) != 0 since Math.PI is not exact.
  EXPECT_EQ(6.123233995736766e-17, fdlibm_cos(1.5707963267948966));
  // Test cos for various phases.
  EXPECT_EQ(0.7071067811865474, fdlibm_cos(7.0 / 4 * kPI));
  EXPECT_EQ(0.7071067811865477, fdlibm_cos(9.0 / 4 * kPI));
  EXPECT_EQ(-0.7071067811865467, fdlibm_cos(11.0 / 4 * kPI));
  EXPECT_EQ(-0.7071067811865471, fdlibm_cos(13.0 / 4 * kPI));
  EXPECT_EQ(0.9367521275331447, fdlibm_cos(1000000.0));
  EXPECT_EQ(-3.435757038074824e-12, fdlibm_cos(1048575.0 / 2 * kPI));

  // Test Hayne-Panek reduction.
  EXPECT_EQ(-0.9258790228548379e0, fdlibm_cos(kTwo120));
  EXPECT_EQ(-0.9258790228548379e0, fdlibm_cos(-kTwo120));
}

TEST(Ieee754, FdlibmSin) {
  // Test values mentioned in the EcmaScript spec.
  EXPECT_THAT(fdlibm_sin(kQNaN), IsNaN());
  EXPECT_THAT(fdlibm_sin(kSNaN), IsNaN());
  EXPECT_THAT(fdlibm_sin(kInfinity), IsNaN());
  EXPECT_THAT(fdlibm_sin(-kInfinity), IsNaN());

  // Tests for sin for |x| < pi/4
  EXPECT_EQ(-kInfinity, Divide(1.0, fdlibm_sin(-0.0)));
  EXPECT_EQ(kInfinity, Divide(1.0, fdlibm_sin(0.0)));
  // sin(x) = x for x < 2^-27
  EXPECT_EQ(2.3283064365386963e-10, fdlibm_sin(2.3283064365386963e-10));
  EXPECT_EQ(-2.3283064365386963e-10, fdlibm_sin(-2.3283064365386963e-10));
  // sin(pi/8) = sqrt(sqrt(2)-1)/2^(3/4)
  EXPECT_EQ(0.3826834323650898, fdlibm_sin(0.39269908169872414));
  EXPECT_EQ(-0.3826834323650898, fdlibm_sin(-0.39269908169872414));

  // Tests for sin.
  EXPECT_EQ(0.479425538604203, fdlibm_sin(0.5));
  EXPECT_EQ(-0.479425538604203, fdlibm_sin(-0.5));
  EXPECT_EQ(1, fdlibm_sin(kPI / 2.0));
  EXPECT_EQ(-1, fdlibm_sin(-kPI / 2.0));
  // Test that sin(Math.PI) != 0 since Math.PI is not exact.
  EXPECT_EQ(1.2246467991473532e-16, fdlibm_sin(kPI));
  EXPECT_EQ(-7.047032979958965e-14, fdlibm_sin(2200.0 * kPI));
  // Test sin for various phases.
  EXPECT_EQ(-0.7071067811865477, fdlibm_sin(7.0 / 4.0 * kPI));
  EXPECT_EQ(0.7071067811865474, fdlibm_sin(9.0 / 4.0 * kPI));
  EXPECT_EQ(0.7071067811865483, fdlibm_sin(11.0 / 4.0 * kPI));
  EXPECT_EQ(-0.7071067811865479, fdlibm_sin(13.0 / 4.0 * kPI));
  EXPECT_EQ(-3.2103381051568376e-11, fdlibm_sin(1048576.0 / 4 * kPI));

  // Test Hayne-Panek reduction.
  EXPECT_EQ(0.377820109360752e0, fdlibm_sin(kTwo120));
  EXPECT_EQ(-0.377820109360752e0, fdlibm_sin(-kTwo120));
}

#else

TEST(Ieee754, Cos) {
  // Test values mentioned in the EcmaScript spec.
  EXPECT_THAT(cos(kQNaN), IsNaN());
  EXPECT_THAT(cos(kSNaN), IsNaN());
  EXPECT_THAT(cos(kInfinity), IsNaN());
  EXPECT_THAT(cos(-kInfinity), IsNaN());

  // Tests for cos for |x| < pi/4
  EXPECT_EQ(1.0, 1 / cos(-0.0));
  EXPECT_EQ(1.0, 1 / cos(0.0));
  // cos(x) = 1 for |x| < 2^-27
  EXPECT_EQ(1, cos(2.3283064365386963e-10));
  EXPECT_EQ(1, cos(-2.3283064365386963e-10));
  // Test KERNELCOS for |x| < 0.3.
  // cos(pi/20) = sqrt(sqrt(2)*sqrt(sqrt(5)+5)+4)/2^(3/2)
  EXPECT_EQ(0.9876883405951378, cos(0.15707963267948966));
  // Test KERNELCOS for x ~= 0.78125
  EXPECT_EQ(0.7100335477927638, cos(0.7812504768371582));
  EXPECT_EQ(0.7100338835660797, cos(0.78125));
  // Test KERNELCOS for |x| > 0.3.
  // cos(pi/8) = sqrt(sqrt(2)+1)/2^(3/4)
  EXPECT_EQ(0.9238795325112867, cos(0.39269908169872414));
  // Test KERNELTAN for |x| < 0.67434.
  EXPECT_EQ(0.9238795325112867, cos(-0.39269908169872414));

  // Tests for cos.
  EXPECT_EQ(1, cos(3.725290298461914e-9));
  // Cover different code paths in KERNELCOS.
  EXPECT_EQ(0.9689124217106447, cos(0.25));
  EXPECT_EQ(0.8775825618903728, cos(0.5));
  EXPECT_EQ(0.7073882691671998, cos(0.785));
  // Test that cos(Math.PI/2) != 0 since Math.PI is not exact.
  EXPECT_EQ(6.123233995736766e-17, cos(1.5707963267948966));
  // Test cos for various phases.
  EXPECT_EQ(0.7071067811865474, cos(7.0 / 4 * kPI));
  EXPECT_EQ(0.7071067811865477, cos(9.0 / 4 * kPI));
  EXPECT_EQ(-0.7071067811865467, cos(11.0 / 4 * kPI));
  EXPECT_EQ(-0.7071067811865471, cos(13.0 / 4 * kPI));
  EXPECT_EQ(0.9367521275331447, cos(1000000.0));
  EXPECT_EQ(-3.435757038074824e-12, cos(1048575.0 / 2 * kPI));

  // Test Hayne-Panek reduction.
  EXPECT_EQ(-0.9258790228548379e0, cos(kTwo120));
  EXPECT_EQ(-0.9258790228548379e0, cos(-kTwo120));
}

TEST(Ieee754, Sin) {
  // Test values mentioned in the EcmaScript spec.
  EXPECT_THAT(sin(kQNaN), IsNaN());
  EXPECT_THAT(sin(kSNaN), IsNaN());
  EXPECT_THAT(sin(kInfinity), IsNaN());
  EXPECT_THAT(sin(-kInfinity), IsNaN());

  // Tests for sin for |x| < pi/4
  EXPECT_EQ(-kInfinity, Divide(1.0, sin(-0.0)));
  EXPECT_EQ(kInfinity, Divide(1.0, sin(0.0)));
  // sin(x) = x for x < 2^-27
  EXPECT_EQ(2.3283064365386963e-10, sin(2.3283064365386963e-10));
  EXPECT_EQ(-2.3283064365386963e-10, sin(-2.3283064365386963e-10));
  // sin(pi/8) = sqrt(sqrt(2)-1)/2^(3/4)
  EXPECT_EQ(0.3826834323650898, sin(0.39269908169872414));
  EXPECT_EQ(-0.3826834323650898, sin(-0.39269908169872414));

  // Tests for sin.
  EXPECT_EQ(0.479425538604203, sin(0.5));
  EXPECT_EQ(-0.479425538604203, sin(-0.5));
  EXPECT_EQ(1, sin(kPI / 2.0));
  EXPECT_EQ(-1, sin(-kPI / 2.0));
  // Test that sin(Math.PI) != 0 since Math.PI is not exact.
  EXPECT_EQ(1.2246467991473532e-16, sin(kPI));
  EXPECT_EQ(-7.047032979958965e-14, sin(2200.0 * kPI));
  // Test sin for various phases.
  EXPECT_EQ(-0.7071067811865477, sin(7.0 / 4.0 * kPI));
  EXPECT_EQ(0.7071067811865474, sin(9.0 / 4.0 * kPI));
  EXPECT_EQ(0.7071067811865483, sin(11.0 / 4.0 * kPI));
  EXPECT_EQ(-0.7071067811865479, sin(13.0 / 4.0 * kPI));
  EXPECT_EQ(-3.2103381051568376e-11, sin(1048576.0 / 4 * kPI));

  // Test Hayne-Panek reduction.
  EXPECT_EQ(0.377820109360752e0, sin(kTwo120));
  EXPECT_EQ(-0.377820109360752e0, sin(-kTwo120));
}

#endif

TEST(Ieee754, Cosh) {
  // Test values mentioned in the EcmaScript spec.
  EXPECT_THAT(cosh(kQNaN), IsNaN());
  EXPECT_THAT(cosh(kSNaN), IsNaN());
  EXPECT_THAT(cosh(kInfinity), kInfinity);
  EXPECT_THAT(cosh(-kInfinity), kInfinity);
  EXPECT_EQ(1, cosh(0.0));
  EXPECT_EQ(1, cosh(-0.0));
}

TEST(Ieee754, Exp) {
  EXPECT_THAT(exp(kQNaN), IsNaN());
  EXPECT_THAT(exp(kSNaN), IsNaN());
  EXPECT_EQ(0.0, exp(-kInfinity));
  EXPECT_EQ(0.0, exp(-1000));
  EXPECT_EQ(0.0, exp(-745.1332191019412));
  EXPECT_EQ(2.2250738585072626e-308, exp(-708.39641853226408));
  EXPECT_EQ(3.307553003638408e-308, exp(-708.0));
  EXPECT_EQ(4.9406564584124654e-324, exp(-7.45133219101941108420e+02));
  EXPECT_EQ(0.36787944117144233, exp(-1.0));
  EXPECT_EQ(1.0, exp(-0.0));
  EXPECT_EQ(1.0, exp(0.0));
  EXPECT_EQ(1.0, exp(2.2250738585072014e-308));

  // Test that exp(x) is monotonic near 1.
  EXPECT_GE(exp(1.0), exp(0.9999999999999999));
  EXPECT_LE(exp(1.0), exp(1.0000000000000002));

  // Test that we produce the correctly rounded result for 1.
  EXPECT_EQ(kE, exp(1.0));

  EXPECT_EQ(7.38905609893065e0, exp(2.0));
  EXPECT_EQ(1.7976931348622732e308, exp(7.09782712893383973096e+02));
  EXPECT_EQ(2.6881171418161356e+43, exp(100.0));
  EXPECT_EQ(8.218407461554972e+307, exp(709.0));
  EXPECT_EQ(1.7968190737295725e308, exp(709.7822265625e0));
  EXPECT_EQ(kInfinity, exp(709.7827128933841e0));
  EXPECT_EQ(kInfinity, exp(710.0));
  EXPECT_EQ(kInfinity, exp(1000.0));
  EXPECT_EQ(kInfinity, exp(kInfinity));
}

TEST(Ieee754, Expm1) {
  EXPECT_THAT(expm1(kQNaN), IsNaN());
  EXPECT_THAT(expm1(kSNaN), IsNaN());
  EXPECT_EQ(-1.0, expm1(-kInfinity));
  EXPECT_EQ(kInfinity, expm1(kInfinity));
  EXPECT_EQ(0.0, expm1(-0.0));
  EXPECT_EQ(0.0, expm1(0.0));
  EXPECT_EQ(1.718281828459045, expm1(1.0));
  EXPECT_EQ(2.6881171418161356e+43, expm1(100.0));
  EXPECT_EQ(8.218407461554972e+307, expm1(709.0));
  EXPECT_EQ(kInfinity, expm1(710.0));
}

#ifdef V8_USE_LIBM_LOG_POW_FUNCTIONS
namespace {
struct {
  double input1;
  double input2;
  double expected;
} kPowTestData[] = {
    {0xap+0, 0x1.341p+12, kInfinity},
    {-0xf.ffffffffffff8p+1020, -0x3.ffffffffffffep+104, 0x0p+0},
    {0x1.028f5ep+0, -0x8p-152, 0x1p+0},
    {0x2p+0, -0x3.fffap+12, 0x0p+0},
    {-0x1p+0, -0x2.468accp+76, 0x1p+0},
    {-0xf.fffffp-4, -0x2.468acf13579bcp+76, kInfinity},
    {-0xf.fffffp+124, 0x1.fffffep+112, kInfinity},
    {-0x4p-1024, 0x2p+52, 0x0p+0},
    {0xf.fffffp-4, 0x3.e8p+8, 0xf.ffc18079f2218p-4},
    {-0xf.ffffffffffff8p+1020, -0x2p+0, 0x0p+0},
    {-0xf.fffffp+124, -0x7.ffffffffffffcp+104, 0x0p+0},
    {-0x1p+0, -0xf.fffffp+60, 0x1p+0},
    {0x3.3b2e4p+88, -0xb.6p+4, 0x0p+0},
    {0x2p+0, -0x3.fecp+8, 0x2.60dfc14636e2cp-1024},
    {-0xf.fffffp+124, -0x4p+112, 0x0p+0},
    {-0xf.fffffp+124, -0x1.fffffep+64, 0x0p+0},
    {0xf.fffffp-4, 0x7p+0, 0xf.ffff9000015p-4},
    {-0x2p+0, -0x4p+104, 0x0p+0},
    {-0x7.fffap-4, 0x3.fep+8, 0x3.f417d7bc6bd5p-1024},
    {-0xf.ffffffffffff8p+1020, 0x2p+112, kInfinity},
    {0x1.1p+0, 0x1.2p+0, 0x1.1211ae603c375p+0},
    {-0xf.fffffp+124, -0xf.fffffp+124, 0x0p+0},
    {0x2p+0, -0x3.c9ap+8, 0x5.2ff6b54d8a89cp-972},
    {-0x2p+0, 0x1.fffffep+112, kInfinity},
    {-0xf.ffffffffffff8p+1020, -0xf.ffffffffffff8p+60, 0x0p+0},
    {0x1p+0, 0x1.23456789abcdfp+76, 0x1p+0},
    {-0x0p+0, 0x2p+64, 0x0p+0},
    {0x8p-4, 0x3.fe6p+8, 0x3.159ca845541b8p-1024},
    {-0x2p+0, 0x1.fffffep+52, kInfinity},
    {0x8p-4, 0x3.fe2p+8, 0x3.ab031b9f7491p-1024},
    {0xf.fffffp-4, -0x4.8d1598p+124, kInfinity},
    {-0x4p-128, -0x4p+52, kInfinity},
    {-0x1p+0, 0x2.468acf13579bep+124, 0x1p+0},
    {-0xf.ffffffffffff8p+1020, 0xf.fffffp+124, kInfinity},
    {0x1.0000000000001p+0, -0x2.468accp+124, 0x0p+0},
    {0x1p+0, 0x1.4p+0, 0x1p+0},
    {-0x1p+0, -0x1.fffffffffffffp+112, 0x1p+0},
    {-0x4p-128, -0xf.fffffp+60, kInfinity},
    {0x0p+0, 0x8p+124, 0x0p+0},
    {-0xf.fffffp-4, 0x4.8d15ap+60, 0x0p+0},
    {0x1.0000000000001p+0, -0x1.234568p+76, 0x0p+0},
    {0x1p+72, -0x0p+0, 0x1p+0},
    {0xf.ffffffffffff8p+1020, -0x8p-152, 0x1p+0},
    {-0x8p-4, 0x7.ffffffffffffcp+104, 0x0p+0},
    {-0x1.0000000000001p+0, -0x1.23456789abcdep+76, 0x0p+0},
    {-0xf.fffffp-4, 0x2.468acf13579bcp+76, 0x0p+0},
    {0x1.028f5c28f5c28p+0, 0x4p-1076, 0x1p+0},
    {-0xf.ffffffffffff8p+1020, 0x1p+64, kInfinity},
    {0x1p+0, 0x4.8d15ap+60, 0x1p+0},
    {-0x1p+0, -0x2.468accp+124, 0x1p+0},
    {-0xf.fffffp-4, -0x4.8d1598p+124, kInfinity},
    {-0x1p+0, 0x2.468accp+60, 0x1p+0},
    {-0x2.00008p+0, -0x3.c9p+8, -0x7.f87194c4a35bcp-972},
    {0x1.000002p+0, 0xf.ffffffffffff8p+1020, kInfinity},
    {-0x2p+0, 0x4p+52, kInfinity},
    {-0x0p+0, 0x1.fffffffffffffp+112, 0x0p+0},
    {0xf.ffffffffffff8p-4, -0x4.8d15ap+124, kInfinity},
    {0xf.ffffffffffff8p-4, -0x2p+0, 0x1.0000000000001p+0},
    {-0x4p-128, 0x1.fffffep+112, 0x0p+0},
    {-0x1p+0, -0xf.fffffp+124, 0x1p+0},
    {-0x8p-516, -0x2p+0, kInfinity},
    {-0x1.000002p+0, 0x1p+24, 0x7.63991f6e05318p+0},
    {0x1.000002p+0, 0x2.468accp+28, 0x2.1377295ae8b6ap+104},
    {0xf.fffffp-4, 0x4.8d1598p+28, 0x7.b4fa1e8fc265p-108},
    {-0xf.ffffffffffff8p-4, 0x4.8d159e26af37cp+60, 0xb.deabd7ffdaef8p-844},
    {0x8p-4, 0x3.fff8p+12, 0x0p+0},
    {-0x1.000002p+0, 0x1.234566p+76, kInfinity},
    {-0x8p-4, -0x1.fffffep+52, kInfinity},
    {-0xf.ffffffffffff8p+1020, -0x3.fffffcp+112, 0x0p+0},
    {0x8p-4, 0x3.ffeap+12, 0x0p+0},
    {-0x1.0000000000001p+0, -0x1.234568p+76, 0x0p+0},
    {0x8p-4, 0x7.e2p+4, 0x3.ab031b9f7490ep-128},
    {-0x1.000002p+0, 0x1.23456789abcdfp+76, kInfinity},
    {-0x4p-1024, 0xf.fffffp+20, -0x0p+0},
    {0xf.fffffp-4, 0x2.468acf13579bcp+76, 0x0p+0},
    {-0x1.a64503155bc0fp+444, -0x1.5c74e09fee5p+56, 0x0p+0},
    {0xf.fffffp-4, 0x4.8d159e26af37cp+60, 0x0p+0},
    {-0x4p-1076, -0x3p+0, -kInfinity},
    {-0x0p+0, 0xf.fffffp+20, -0x0p+0},
    {-0x0p+0, 0xf.ffffffffffff8p+60, 0x0p+0},
    {-0x8p-152, -0x3p+0, -0x8p+444},
    {-0x1p+0, -0x4.8d159e26af37cp+60, 0x1p+0},
    {0x1.000002p+0, 0x2.468adp+124, kInfinity},
    {-0xf.fffffp-4, 0x2.468adp+76, 0x0p+0},
    {-0xf.fffffp+124, -0xf.fffffp+60, 0x0p+0},
    {-0x4p-1024, -0x1.fffffep+52, kInfinity},
    {0xf.ffffffffffff8p-4, 0x4.8d15ap+124, 0x0p+0},
    {-0x2p+256, 0x5p+0, -kInfinity},
    {0x1.0000000000001p+0, -0x7p+0, 0xf.fffffffffff9p-4},
    {-0x8p-260, -0x4p+0, kInfinity},
    {-0x4p-128, 0x8p+104, 0x0p+0},
    {0xf.fffffp+124, 0xf.ffffffffffff8p+1020, kInfinity},
    {-0x8p+40, 0x5p+0, -0x8p+212},
    {-0xf.fffffp-4, -0x2.468accp+76, kInfinity},
    {-0x8p-972, -0x4p+52, kInfinity},
    {-0x1p+0, 0x3.ffffffffffffep+112, 0x1p+0},
    {-0x1.000002p+0, 0x2.468acf13579bcp+124, kInfinity},
    {-0x1p+0, 0x1.23456789abcdep+76, 0x1p+0},
    {-0xf.fffffp+124, 0x1p+64, kInfinity},
    {-0xf.fffffp+124, -0x1.fffffffffffffp+112, 0x0p+0},
    {-0x8p-516, -0x3p+0, -kInfinity},
    {0xf.ffffffffffff8p-4, -0x4p+0, 0x1.0000000000002p+0},
    {-0x1p+0, 0x1.fffffep+52, 0x1p+0},
    {0xf.fffffp-4, -0x4.8d1598p+60, kInfinity},
    {-0x8p-4, 0xf.fffffp+124, 0x0p+0},
    {-0x2p+0, -0xf.fffffp+124, 0x0p+0},
    {-0x1.000002p+0, 0xf.fffffp+124, kInfinity},
    {0x1.000002p+0, 0x1.234568p+76, kInfinity},
    {0x2.00006p+0, -0x3.c9p+8, 0x7.fa5483d757aa4p-972},
    {-0x1p+0, 0x3.fffffcp+52, 0x1p+0},
    {-0xf.ffffffffffff8p+1020, -0x1.fffffep+64, 0x0p+0},
    {0x7.fff98p-4, 0x3.fffp+12, 0x0p+0},
    {0x1.0000000000001p+0, -0x5p+0, 0xf.fffffffffffbp-4},
    {-0xap+0, 0x0p+0, 0x1p+0},
    {0x8p-4, 0x3.fff2p+12, 0x0p+0},
    {0xf.ffffffffffff8p-4, -0x1p+0, 0x1.0000000000001p+0},
    {-0x1.000002p+0, -0x2.468acf13579bep+60, 0x0p+0},
    {0xap+0, -0x0p+0, 0x1p+0},
    {-0x4p-128, -0x2p+0, 0x1p+252},
    {-0x0p+0, 0x3.fffffcp+104, 0x0p+0},
    {-0x1p+0, -0x1.234568p+76, 0x1p+0},
    {-0x1p+0, -0x4.8d15ap+124, 0x1p+0},
    {0x1.028f5c28f5c28p+0, 0x8p-152, 0x1p+0},
    {-0x7.fff9p-4, 0x7.ep+4, 0x3.fe475e27e237cp-128},
    {0x2p+0, -0x3.ffe6p+12, 0x0p+0},
    {0xcp-4, 0x1.4p+0, 0xb.2ad170c81b418p-4},
    {-0x2.00004p+0, -0x3.c9p+8, -0x7.fc37e555601fp-972},
    {-0x4p-1024, 0x2p+0, 0x0p+0},
    {-0x0p+0, 0x1p+0, -0x0p+0},
    {0x3.3b2e3cp+88, 0xb.6p+4, kInfinity},
    {0xf.ffffffffffff8p-4, -0x6p+0, 0x1.0000000000003p+0},
    {0x1.0000000000001p+0, -0x2p+0, 0xf.fffffffffffep-4},
    {0x1p+0, 0x2.468adp+60, 0x1p+0},
    {-0x1p+0, 0x4p+112, 0x1p+0},
    {-0x1p+0, -0x4.8d159e26af378p+124, 0x1p+0},
    {-0x8p-972, 0xf.ffffffffffff8p+60, 0x0p+0},
    {-0x8p-972, 0x2p+64, 0x0p+0},
    {-0x0p+0, 0xb.19999999999ap+0, 0x0p+0},
    {-0x1p+0, -0x4p+52, 0x1p+0},
    {-0xf.ffffffffffff8p+1020, 0x2p+0, kInfinity},
    {0xf.d70a3d70a3d7p-4, 0x4p-1076, 0x1p+0},
    {-0x8p-972, 0x1.fffffffffffffp+112, 0x0p+0},
    {-0x1p+0, -0x3.fffffcp+52, 0x1p+0},
    {0x1.000002p+0, 0x2.468accp+124, kInfinity},
    {-0xf.fffffp-4, 0x4.8d159e26af37cp+124, 0x0p+0},
    {-0x1p+0, -0xf.fffffp+20, -0x1p+0},
    {0x1.000002p+0, 0x2.468adp+60, kInfinity},
    {0x1.0000000000001p+0, 0x2.468acf13579bep+124, kInfinity},
    {-0x4p-1024, -0x1p+64, kInfinity},
    {0x1.000002p+0, 0x4p+28, 0x1.95e4816b61bdcp+184},
    {0x1p+72, 0x1p+72, kInfinity},
    {0xf.ffffffffffff8p-4, 0x1p+0, 0xf.ffffffffffff8p-4},
    {0x1p+0, 0x4.8d15ap+124, 0x1p+0},
    {-0x2.0000cp+0, -0x7.ep+4, 0x3.ff43119376c44p-128},
    {-0x8p-4, -0x7.fffff8p+104, kInfinity},
    {-0x8p-4, -0x3.fffffcp+112, kInfinity},
    {0x8p-4, 0x7.e6p+4, 0x3.159ca845541b6p-128},
    {-0x4p-128, -0x1.fffffep+52, kInfinity},
    {-0x8p-68, -0x5p+0, -0x2p+324},
    {-0x1.00000ep+0, 0xf.ffffffffffff8p+1020, kInfinity},
    {-0xf.fffffp+124, 0x3.ffffffffffffep+52, kInfinity},
    {-0x1p+0, 0x1.234568p+76, 0x1p+0},
    {-0xf.ffffffffffff8p-4, -0x4.8d159e26af378p+124, kInfinity},
    {-0xf.fffffp+124, 0x3.fffffcp+104, kInfinity},
    {-0x1p+0, 0x8p+104, 0x1p+0},
    {-0x2p+0, 0x1.fffffep+24, kInfinity},
    {0x8p-4, 0x3.fff6p+12, 0x0p+0},
    {0xf.fffffp-4, 0x4.8d159e26af37cp+124, 0x0p+0},
    {-0x2.00004p+0, -0x3.fep+8, 0x3.fe017f8acd51p-1024},
    {-0x1p+0, 0x1.fffffep+112, 0x1p+0},
    {0x7.fffb8p-4, 0x3.ffep+12, 0x0p+0},
    {0x2.00002p+0, -0x3.c9p+8, 0x7.fe1bb959dfbfp-972},
    {0x8p-4, 0x3.ffeep+12, 0x0p+0},
    {-0xf.ffffffffffff8p+1020, 0xf.fffffp+60, kInfinity},
    {-0xf.ffffffffffff8p-4, 0x2.468acf13579bcp+76, 0x0p+0},
    {-0x8p-4, -0xf.fffffp+60, kInfinity},
    {-0x0p+0, 0x3.ffffffffffffep+52, 0x0p+0},
    {0x1.000002p+0, 0x3p+0, 0x1.00000600000cp+0},
    {-0x2p+0, -0x1.fffffffffffffp+64, 0x0p+0},
    {0x1.000002p+0, -0x3p+0, 0xf.ffffa000018p-4},
    {0x1.0000000000001p+0, 0x2p+0, 0x1.0000000000002p+0},
    {-0x4p-1024, -0x3.fffffcp+112, kInfinity},
    {0x0p+0, 0x1.fffffffffffffp+52, 0x0p+0},
    {-0x1p+0, 0x3.ffffffffffffep+104, 0x1p+0},
    {-0x1p+0, -0x3.ffffffffffffep+52, 0x1p+0},
    {-0xf.fffffp+124, 0x3p+0, -0xf.ffffd000003p+380},
    {-0xf.fffffp+124, -0xf.ffffffffffff8p+60, 0x0p+0},
    {-0x8p-4, -0x7.ffffffffffffcp+104, kInfinity},
    {-0x1p+0, 0x4.8d1598p+60, 0x1p+0},
    {-0x8p-4, 0x3.ffffffffffffep+104, 0x0p+0},
    {-0x1p+0, 0x1p+64, 0x1p+0},
    {-0x1p+0, -0x1.fffffep+52, 0x1p+0},
    {0x7.fff98p-4, 0x3.ffep+12, 0x0p+0},
    {-0xf.fffffp+124, 0x2p+0, 0xf.ffffe000001p+252},
    {-0x1p+0, -0x7.ffffffffffffcp+104, 0x1p+0},
    {-0x8p-208, -0x5p+0, -kInfinity},
    {-0xf.ffffffffffff8p-4, -0x4.8d15ap+60, 0x1.5914feaeb8c2cp+840},
    {0xap+0, -0x3p+0, 0x4.189374bc6a7fp-12},
    {-0x4p-128, 0x4p+52, 0x0p+0},
    {-0x1p+0, 0x2p+52, 0x1p+0},
    {-0xf.fffffp-4, 0x4.8d1598p+124, 0x0p+0},
    {-0x0p+0, 0xf.fffffp+60, 0x0p+0},
    {-0x8p-4, -0x3.ffffffffffffep+112, kInfinity},
    {0xap+0, 0x1.343p+12, kInfinity},
    {-0x1p+0, 0x2.468adp+60, 0x1p+0},
    {0x1.028f5cp+0, 0x4p-1076, 0x1p+0},
    {0x1.028f5ep+0, -0x4p-1076, 0x1p+0},
    {-0x0p+0, 0xb.1999ap+0, 0x0p+0},
    {0x1p+0, 0x2.468accp+60, 0x1p+0},
    {-0x8p-972, 0x4p+104, 0x0p+0},
    {0x1p+0, 0x4.8d1598p+60, 0x1p+0},
    {0x1p+0, 0x7p+0, 0x1p+0},
    {-0x1.a64503155bc0fp+444, -0x1.5c74e2p+56, 0x0p+0},
    {0xf.ffffffffffff8p+1020, -0x4p-1076, 0x1p+0},
    {0x1.000002p+0, 0x1.23456789abcdfp+76, kInfinity},
    {0xf.d70a3p-4, -0x8p-152, 0x1p+0},
    {-0x4p+340, 0x3p+0, -kInfinity},
    {-0x1p+0, -0x1.fffffep+24, 0x1p+0},
    {-0x2p+0, 0x3.ffffffffffffep+112, kInfinity},
    {0xap+0, -0x6p+0, 0x1.0c6f7a0b5ed8dp-20},
    {0x1p+0, 0x4p-1076, 0x1p+0},
    {-0x0p+0, 0x4p-1076, 0x0p+0},
    {-0x1.0000000000001p+0, 0x2.468acf13579bep+124, kInfinity},
    {0x2p+0, -0x3.fff8p+12, 0x0p+0},
    {-0xf.fffffp+124, -0x3.fffffcp+112, 0x0p+0},
    {-0x2.00008p+0, -0x7.ep+4, 0x3.ff8207cfecaaap-128},
    {-0xf.fffffp+124, 0x1.fffffffffffffp+52, -kInfinity},
    {0x1p+0, -0x2.468adp+124, 0x1p+0},
    {0xf.fffffp-4, 0x6.4p+4, 0xf.fff9c001356p-4},
    {-0xf.fffffp-4, 0x6.4p+4, 0xf.fff9c001356p-4},
    {-0x8p-972, -0x7.ffffffffffffcp+104, kInfinity},
    {-0xf.fffffp-4, -0x4.8d159e26af37cp+124, kInfinity},
    {-0x4p-1024, -0x4p+104, kInfinity},
    {-0x1p+0, 0x3.fffffcp+104, 0x1p+0},
    {-0x8p-972, -0x3p+0, -kInfinity},
    {0xf.fffffp+124, -0x8p-152, 0x1p+0},
    {0xf.fffffp-4, 0x4.8d15ap+124, 0x0p+0},
    {-0xf.ffffffffffff8p-4, -0x2.468accp+76, kInfinity},
    {0xf.d70a3d70a3d78p-4, 0x8p-152, 0x1p+0},
    {0x1.000002p+0, -0x2p+0, 0xf.ffffc00000cp-4},
    {-0x2p+0, -0x7.fffff8p+104, 0x0p+0},
    {-0x1p+0, 0x4.8d159e26af37cp+124, 0x1p+0},
    {0x2.00006p+0, -0x3.fffp+12, 0x0p+0},
    {0x1p+0, 0x2.468adp+124, 0x1p+0},
    {-0x0p+0, 0x1.bp+4, -0x0p+0},
    {0x0p+0, 0xb.1999999999998p+0, 0x0p+0},
    {-0x1p+0, -0x2.468adp+124, 0x1p+0},
    {0x1.059c76p+0, 0xf.fc05fp+8, 0xf.ffe5535a38f98p+124},
    {-0x4p-128, 0x2p+52, 0x0p+0},
    {0x1.028f5cp+0, 0x8p-152, 0x1p+0},
    {-0xf.fffffp+124, -0x1.5c74ep+56, 0x0p+0},
    {0x2.000584p+0, -0x3.fep+8, 0x3.d4e5475408a4p-1024},
    {-0x4p-128, 0x1.fffffffffffffp+52, -0x0p+0},
    {0x2p+0, -0x3.ffe4p+12, 0x0p+0},
    {0x1p+0, 0x1.234568p+76, 0x1p+0},
    {-0x4p-128, 0x1.fffffep+24, 0x0p+0},
    {-0x2p+64, 0x3p+0, -0x8p+192},
    {0x1.0000000000001p+0, 0x7p+0, 0x1.0000000000007p+0},
    {-0x4p-1024, -0x1.fffffffffffffp+112, kInfinity},
    {-0x1.000002p+0, -0x2.468accp+28, 0x7.b4fd685e23a2cp-108},
    {0xf.fffffp-4, -0x2.468acf13579bcp+76, kInfinity},
    {0x1p+0, -0x4.8d159e26af378p+124, 0x1p+0},
    {0xap+0, -0x5p+0, 0xa.7c5ac471b4788p-20},
    {-0xf.ffffffffffff8p+1020, 0x7.ffffffffffffcp+104, kInfinity},
    {0x7.fff88p-4, 0x7.ep+4, 0x3.fe27ec152f28cp-128},
    {-0xf.ffffffffffff8p+1020, 0x1.fffffep+112, kInfinity},
    {-0x8p-972, 0x3.ffffffffffffep+112, 0x0p+0},
    {0x1p+0, -0x2.468acf13579bcp+76, 0x1p+0},
    {-0x1p+0, 0x4p+52, 0x1p+0},
    {-0x1.00000ep+0, 0xf.fffffp+124, kInfinity},
    {-0x8p-36, -0x4p+0, 0x1p+132},
    {-0x1p+0, 0xf.fffffp+20, -0x1p+0},
    {0x1.0000000000001p+0, 0x6p+0, 0x1.0000000000006p+0},
    {-0x2p+64, 0x5p+0, -0x2p+324},
    {-0x4p-128, -0xf.ffffffffffff8p+60, kInfinity},
    {-0x1p+0, -0x1.23456789abcdfp+76, 0x1p+0},
    {0x1.000002p+0, 0x1.234566p+76, kInfinity},
    {0x1p+0, 0x4.8d159e26af37cp+60, 0x1p+0},
    {0xf.fffffp-4, 0x4.8d1598p+60, 0x0p+0},
    {0x2p+0, -0x3.fe513p+8, 0x3.35ec906f22fbcp-1024},
    {-0x1p+0, 0x2.468acf13579bcp+76, 0x1p+0},
    {-0xf.fffffp+124, -0x7.fffff8p+104, 0x0p+0},
    {0x1.0000000000001p+0, 0x1p+0, 0x1.0000000000001p+0},
    {-0x8p-4, -0x1.fffffep+112, kInfinity},
    {-0x1p+0, 0x4p+104, 0x1p+0},
    {-0xf.ffffffffffff8p+1020, 0x5p+0, -kInfinity},
    {0x1.000002p+0, 0xf.fffffp+124, kInfinity},
    {-0x8p-972, -0xf.fffffp+60, kInfinity},
    {-0x4p-128, -0x1.fffffffffffffp+52, -kInfinity},
    {-0x1p+0, 0x3.ffffffffffffep+52, 0x1p+0},
    {0xf.d70a4p-4, -0x8p-152, 0x1p+0},
    {-0xf.ffffffffffff8p-4, 0x2.468accp+76, 0x0p+0},
    {-0xf.ffffffffffff8p-4, 0x4.8d1598p+124, 0x0p+0},
    {-0x2p-44, -0x3p+0, -0x2p+128},
    {-0xf.fffffp+124, 0x4p+0, 0xf.ffffc000006p+508},
    {-0x1p+0, 0x1.fffffep+64, 0x1p+0},
    {0x1.000002p+0, 0x2.468acf13579bep+60, kInfinity},
    {-0x2p+0, -0x3.ffffffffffffep+104, 0x0p+0},
    {0x7.fffa8p-4, 0x3.fffp+12, 0x0p+0},
    {-0x1p+0, 0x1.fffffffffffffp+64, 0x1p+0},
    {-0x8p-4, -0x1.fffffep+24, kInfinity},
    {0x0p+0, 0x1.fffffffffffffp+112, 0x0p+0},
    {0x1.0000000000001p+0, 0x5p+0, 0x1.0000000000005p+0},
    {0x1p+0, -0x2p+0, 0x1p+0},
    {-0xf.ffffffffffff8p-4, -0x4.8d15ap+124, kInfinity},
    {-0x4p-128, -0x3.fffffcp+112, kInfinity},
    {-0x4p-128, -0x3.ffffffffffffep+112, kInfinity},
    {-0x2p+0, -0x7.ep+4, 0x4p-128},
    {0x2p+0, -0x3.c92p+8, 0x7.5606373ee921cp-972},
    {0x8p-4, 0x7.eep+4, 0x2.2e57078faa2f6p-128},
    {-0x1.0000000000001p+0, -0x2.468acf13579bcp+124, 0x0p+0},
    {-0x2p+0, -0x1.fffffep+24, 0x0p+0},
    {-0x1.0000000000001p+0, 0x2.468adp+60, 0x1.5914feaeb89dfp+840},
    {-0x8p-4, 0x3.fffffcp+112, 0x0p+0},
    {0x4p-1076, -0x4p-1076, 0x1p+0},
    {0x7.fffa8p-4, 0x3.fep+8, 0x3.f5147f68d3fecp-1024},
    {-0xf.ffffffffffff8p+1020, -0x1p+64, 0x0p+0},
    {-0x0p+0, 0x2p+0, 0x0p+0},
    {0x1p+0, 0x2.468accp+124, 0x1p+0},
    {-0xf.ffffffffffff8p-4, -0x4.8d159e26af37cp+124, kInfinity},
    {-0x2.00008p+0, -0x3.fffp+12, -0x0p+0},
    {0xf.fffffp+124, 0x4p-1076, 0x1p+0},
    {0x2p+0, -0x3.c98p+8, 0x5.a827999fcef34p-972},
    {0x1.0000000000001p+0, 0x1.234568p+76, kInfinity},
    {-0x4p-1024, -0x4p+52, kInfinity},
    {-0x1.000002p+0, 0x2.468adp+124, kInfinity},
    {-0x1.0000000000001p+0, -0x2.468acf13579bep+60, 0xb.deabd7ffdc338p-844},
    {-0x2p+512, 0x4p+0, kInfinity},
    {-0x1p+0, 0x2.468acf13579bep+60, 0x1p+0},
    {-0x0p+0, 0x8p+104, 0x0p+0},
    {0xf.fffffp-4, -0x3p+0, 0x1.000003000006p+0},
    {0x8p-4, 0x7.ecp+4, 0x2.60dfc14636e2ap-128},
    {-0x2p+0, -0x2p+112, 0x0p+0},
    {-0xf.fffffp-4, -0x4p+28, 0x1.4259ab1a8c765p+92},
    {0x1p+0, -0x4p+0, 0x1p+0},
    {0x1.0000000000001p+0, -0x2.468accp+60, 0xb.ded059d22f858p-844},
    {-0x8p-972, -0x1p+64, kInfinity},
    {-0xf.fffffp+124, -0xf.fffffp+20, -0x0p+0},
    {-0xf.fffffp+124, -0x1.fffffffffffffp+64, 0x0p+0},
    {0x2p+0, -0x7.e4p+4, 0x3.5d13f32b5a75ap-128},
    {-0x1.0000000000001p+0, -0x1.23456789abcdfp+76, 0x0p+0},
    {0xap+0, 0x0p+0, 0x1p+0},
    {0x1.000002p+0, -0x1.234568p+76, 0x0p+0},
    {-0x0p+0, 0x3.fffffcp+112, 0x0p+0},
    {-0x8p-4, -0x1.fffffffffffffp+52, -kInfinity},
    {0xf.ffffffffffff8p-4, -0x2.468accp+76, kInfinity},
    {0xf.fffffp-4, -0x6.4p+4, 0x1.0000640013bap+0},
    {0x1p+0, -0x2.468acf13579bcp+124, 0x1p+0},
    {0x2p+0, -0x3.fe2p+8, 0x3.ab031b9f7491p-1024},
    {0xf.fffffp-4, -0x2.468adp+76, kInfinity},
    {0x2p+0, -0x3.c96p+8, 0x6.2b39508aa836cp-972},
    {0xf.ffffffffffff8p-4, 0x2.468acf13579bcp+76, 0x0p+0},
    {-0x4p-1024, 0x3p+0, -0x0p+0},
    {-0x8p-972, 0x3.ffffffffffffep+52, 0x0p+0},
    {-0x8p-4, 0x1.fffffep+112, 0x0p+0},
    {-0x2p+0, -0x1.fffffffffffffp+52, -0x0p+0},
    {-0x4p-1024, 0x1p+64, 0x0p+0},
    {-0xf.fffffp-4, -0x1p+24, 0x2.b7e152be7b972p+0},
    {0x1p+0, 0x8p-152, 0x1p+0},
    {0x2p+0, -0x7.eep+4, 0x2.2e57078faa2f6p-128},
    {0x1.000002p+0, -0x1p+0, 0xf.ffffe000004p-4},
    {-0xf.fffffp-4, 0x4p+28, 0xc.b4e8a2f3c38e8p-96},
    {0x7.fff88p-4, 0x3.ffep+12, 0x0p+0},
    {0xf.d70a4p-4, 0x8p-152, 0x1p+0},
    {-0x2p+512, 0x2p+0, kInfinity},
    {-0x8p-4, 0x4p+104, 0x0p+0},
    {0x1.00000ep+0, 0xf.fffffp+124, kInfinity},
    {0xf.fffffp-4, 0x5p+0, 0xf.ffffb00000ap-4},
    {0x1.0000000000001p+0, -0x4p+0, 0xf.fffffffffffcp-4},
    {0x1p+0, -0x2.468accp+124, 0x1p+0},
    {-0x2p+32, 0x4p+0, 0x1p+132},
    {0x0p+0, 0x2p+112, 0x0p+0},
    {0xf.fffffp-4, 0x4p+0, 0xf.ffffc000006p-4},
    {0x2.0000ep+0, -0x3.fffp+12, 0x0p+0},
    {0x1.0000000000001p+0, -0x2.468acf13579bep+124, 0x0p+0},
    {0x1p+0, -0x4p-1076, 0x1p+0},
    {-0x1.0000000000001p+0, 0x2.468adp+124, kInfinity},
    {-0x4p-1024, -0x3.ffffffffffffep+52, kInfinity},
    {-0x8p-972, 0x1p+0, -0x8p-972},
    {0xf.ffffffffffff8p-4, 0x6p+0, 0xf.fffffffffffdp-4},
    {-0x4p-128, 0x3.ffffffffffffep+112, 0x0p+0},
    {-0x2p+0, 0x3.ffffffffffffep+104, kInfinity},
    {0x8p-4, 0x3.fffcp+12, 0x0p+0},
    {-0x1p+0, -0x1.fffffep+64, 0x1p+0},
    {-0x1p+0, -0x3.fffffcp+104, 0x1p+0},
    {-0x4p-1024, 0x1.fffffffffffffp+52, -0x0p+0},
    {-0x0p+0, 0x0p+0, 0x1p+0},
    {0x0p+0, 0x3.ffffffffffffep+104, 0x0p+0},
    {-0x8p-972, 0xf.fffffp+124, 0x0p+0},
    {-0x1.0000000000001p+0, 0x1.23456789abcdfp+76, kInfinity},
    {0x3.3b2e3c9fd0802p+88, 0xb.6p+4, kInfinity},
    {-0x8p-972, 0x1.fffffffffffffp+64, 0x0p+0},
    {-0xf.fffffp+124, 0x3.fffffcp+52, kInfinity},
    {0x2.00002p+0, -0x3.fep+8, 0x3.ff009fe55b7f8p-1024},
    {0x0p+0, 0x4p+0, 0x0p+0},
    {-0x4p-128, 0xf.ffffffffffff8p+1020, 0x0p+0},
    {-0xf.ffffffffffff8p+1020, 0x3.ffffffffffffep+52, kInfinity},
    {0x1.000002p+0, 0x2.468acf13579bep+124, kInfinity},
    {-0x1.000002p+0, -0x1.23456789abcdep+76, 0x0p+0},
    {-0x8p-972, -0xf.ffffffffffff8p+60, kInfinity},
    {0x0p+0, 0xb.19999p+0, 0x0p+0},
    {-0x8p-972, 0xf.ffffffffffff8p+1020, 0x0p+0},
    {-0x8p-68, -0x4p+0, 0x1p+260},
    {0xf.ffffffffffff8p-4, 0x4.8d15ap+60, 0xb.dea0deefbcfdp-844},
    {-0x1p+0, -0x2.468acf13579bcp+124, 0x1p+0},
    {0xap+0, -0x1.343p+12, 0x0p+0},
    {0x1p+0, 0x4.8d159e26af37cp+124, 0x1p+0},
    {0xf.fffffp-4, -0x2.468accp+76, kInfinity},
    {-0x2p+0, 0x4p+112, kInfinity},
    {0x1.0000000000001p+0, -0x1.23456789abcdep+76, 0x0p+0},
    {0x2p+0, -0x3.fffep+12, 0x0p+0},
    {-0xf.fffffp+124, 0x3.ffffffffffffep+112, kInfinity},
    {-0x1.000002p+0, -0x1.234568p+76, 0x0p+0},
    {0x8p-4, 0x3.c9ap+8, 0x5.2ff6b54d8a89cp-972},
    {-0xf.fffffp+124, 0x3.ffffffffffffep+104, kInfinity},
    {0x8p-152, -0x8p-152, 0x1p+0},
    {-0x1p+0, 0xf.ffffffffffff8p+60, 0x1p+0},
    {-0x2p+0, -0x1p+64, 0x0p+0},
    {-0x7.fffbp-4, 0x3.fep+8, 0x3.f6116617cd3a4p-1024},
    {0x4p-1076, -0x8p-152, 0x1p+0},
    {0x1p+0, -0x1p+0, 0x1p+0},
    {0xf.fffffp-4, -0x1p+0, 0x1.000001000001p+0},
    {-0xf.ffffffffffff8p+1020, 0x3.ffffffffffffep+104, kInfinity},
    {-0x8p-4, -0x7.ep+4, 0x4p+124},
    {-0x8p-972, 0x3.fffffcp+104, 0x0p+0},
    {0xf.ffffffffffff8p+1020, 0xf.ffffffffffff8p+1020, kInfinity},
    {-0x4p-1024, -0x2p+64, kInfinity},
    {0x1.028f5ep+0, 0x4p-1076, 0x1p+0},
    {-0x4p-128, -0x3.ffffffffffffep+104, kInfinity},
    {0xf.ffffffffffff8p-4, -0x2.468adp+76, kInfinity},
    {-0x4p-128, 0x7.fffff8p+104, 0x0p+0},
    {-0x7.fffbp-4, 0x3.fffp+12, -0x0p+0},
    {0x1p+0, 0x4.8d1598p+124, 0x1p+0},
    {0x1.028f5cp+0, -0x4p-1076, 0x1p+0},
    {-0x8p-972, -0xf.ffffffffffff8p+1020, kInfinity},
    {-0x4p-1024, 0x4p+52, 0x0p+0},
    {0x1p+0, -0x1.4p+0, 0x1p+0},
    {0x1.0000000000001p+0, 0x1.234566p+76, kInfinity},
    {-0xf.fffffp+124, -0x1.5c74e2p+56, 0x0p+0},
    {-0x2p+0, -0xf.fffffp+60, 0x0p+0},
    {-0x8p-972, -0x1.fffffffffffffp+112, kInfinity},
    {0x1.028f5c28f5c29p+0, 0x8p-152, 0x1p+0},
    {0x1.000002p+0, -0x6p+0, 0xf.ffff4000054p-4},
    {0x8p-4, 0x7.eap+4, 0x2.97fb5aa6c544ep-128},
    {-0x8p-972, 0x3p+0, -0x0p+0},
    {0x1.000002p+0, 0x7p+0, 0x1.00000e000054p+0},
    {-0x8p-4, -0x3.ffffffffffffep+52, kInfinity},
    {-0x0p+0, 0x3.ffffffffffffep+104, 0x0p+0},
    {-0xf.fffffp-4, 0x4.8d15ap+124, 0x0p+0},
    {-0x4p-1024, 0x3.ffffffffffffep+112, 0x0p+0},
    {-0xf.ffffffffffff8p-4, 0x4.8d1598p+60, 0xb.ded059d22e418p-844},
    {0x1.00000ep+0, 0xf.ffffffffffff8p+1020, kInfinity},
    {-0x2p+204, 0x5p+0, -kInfinity},
    {-0x0p+0, 0x1.fffffep+112, 0x0p+0},
    {-0x1.0000000000001p+0, 0x1.234566p+76, kInfinity},
    {0x1.028f5c28f5c28p+0, -0x4p-1076, 0x1p+0},
    {-0x1p+0, -0x1.23456789abcdep+76, 0x1p+0},
    {0x8p-152, 0x4p-1076, 0x1p+0},
    {-0x4p-128, -0xf.fffffp+124, kInfinity},
    {0x7.fff88p-4, 0x3.fep+8, 0x3.f1235a29d7748p-1024},
    {-0x1p+0, -0xf.ffffffffffff8p+1020, 0x1p+0},
    {-0x1p+0, -0x2.468acf13579bep+76, 0x1p+0},
    {-0x8p-152, -0x4p+0, 0x1p+596},
    {-0xf.fffffp+124, 0x1.fffffffffffffp+64, kInfinity},
    {0x2.00002p+0, -0x3.fffp+12, 0x0p+0},
    {0xap+0, 0x1.344p+12, kInfinity},
    {0x2p+0, -0x3.c9cp+8, 0x4.c1bf828c6dc54p-972},
    {0x4p-1076, 0x4p-1076, 0x1p+0},
    {-0xf.fffffp+124, 0x2p+112, kInfinity},
    {0xf.fffffp-4, -0x2p+0, 0x1.000002000003p+0},
    {-0x2.0cp+4, 0x0p+0, 0x1p+0},
    {-0x1p+64, 0x1.01p+8, -kInfinity},
    {-0xf.ffffffffffff8p-4, 0x4.8d159e26af37cp+124, 0x0p+0},
    {0xd.73035p-4, -0x1.47bb8p+8, 0x4.523987c590d3p+80},
    {-0x4p+340, 0x4p+0, kInfinity},
    {0xf.fffffp-4, -0x4.8d15ap+60, kInfinity},
    {0x3.3b2e3c9fd0804p+88, 0xb.6p+4, kInfinity},
    {0xf.fffffp+124, 0x8p-152, 0x1p+0},
    {-0x8p-4, -0x8p+104, kInfinity},
    {-0xf.ffffffffffff8p+1020, -0xf.fffffp+60, 0x0p+0},
    {-0x4p-1024, 0x3.ffffffffffffep+52, 0x0p+0},
    {-0x8p-4, 0x2p+64, 0x0p+0},
    {-0xf.fffffp+124, -0x1.fffffep+24, 0x0p+0},
    {0x8p-4, 0x3.c94p+8, 0x6.ba27e656b4eb4p-972},
    {-0x8p-4, -0x1.fffffffffffffp+64, kInfinity},
    {0xf.ffffffffffff8p-4, 0x2p+0, 0xf.ffffffffffffp-4},
    {-0x4p-128, -0x7.ffffffffffffcp+104, kInfinity},
    {-0x4p-1024, -0xf.fffffp+124, kInfinity},
    {0x1p+0, 0x1.234566p+76, 0x1p+0},
    {-0x2p+0, 0x2p+52, kInfinity},
    {0x2.00006p+0, -0x3.ffep+12, 0x0p+0},
    {-0x2p+0, 0xf.fffffp+60, kInfinity},
    {0xf.ffffffffffff8p+1020, 0xf.fffffp+124, kInfinity},
    {-0x1p+0, -0x2p+52, 0x1p+0},
    {-0x1p+0, -0x2p+64, 0x1p+0},
    {-0x8p-4, -0x4p+52, kInfinity},
    {-0x7.fff9p-4, 0x3.fffp+12, -0x0p+0},
    {-0x2p+0, 0x4p+104, kInfinity},
    {-0xf.fffffp+124, -0x1.fffffep+52, 0x0p+0},
    {-0x8p+40, 0x4p+0, 0x1p+172},
    {-0x8p-4, 0x1p+64, 0x0p+0},
    {0x1.028f5c28f5c29p+0, -0x4p-1076, 0x1p+0},
    {-0xf.ffffffffffff8p+1020, 0x4p+104, kInfinity},
    {0x1.0000000000001p+0, -0x1.23456789abcdfp+76, 0x0p+0},
    {-0x4p-1024, -0x4p+112, kInfinity},
    {0x2p+0, -0x3.c94p+8, 0x6.ba27e656b4eb4p-972},
    {-0xf.ffffffffffff8p+1020, 0x1.fffffffffffffp+112, kInfinity},
    {-0x8p-972, 0x1.fffffep+112, 0x0p+0},
    {0x7.fffa8p-4, 0x7.ep+4, 0x3.fea5ba2237dap-128},
    {0x1.000002p+0, -0x2.468accp+124, 0x0p+0},
    {-0x2p+0, -0x4p+112, 0x0p+0},
    {0x1.ce78f2p+0, -0x2.7f1f78p+4, 0x3.c74e2eeb2cdp-36},
    {-0x4p-128, -0xf.fffffp+20, -kInfinity},
    {-0x2p+512, 0x5p+0, -kInfinity},
    {-0x2p+0, -0x3.fffffcp+112, 0x0p+0},
    {-0x2p+0, 0x3.fffffcp+52, kInfinity},
    {-0x8p-972, -0xf.fffffp+124, kInfinity},
    {-0x0p+0, 0x1.fffffep+52, 0x0p+0},
    {0x1p+0, 0x6p+0, 0x1p+0},
    {0x7.fffb8p-4, 0x7.ep+4, 0x3.fee4a6eb430d2p-128},
    {0x0p+0, 0x1.fffffep+112, 0x0p+0},
    {-0x1.0000000000001p+0, -0x2.468acf13579bep+124, 0x0p+0},
    {-0xf.ffffffffffff8p+1020, 0x4p+0, kInfinity},
    {-0x4p-128, 0x3.ffffffffffffep+104, 0x0p+0},
    {-0x8p-4, 0x3.ffffffffffffep+112, 0x0p+0},
    {-0x1.000002p+0, 0x2.468acf13579bep+60, kInfinity},
    {-0x1p+0, -0x4.8d1598p+60, 0x1p+0},
    {-0xf.fffffp+124, 0x4p+104, kInfinity},
    {-0x8p-972, 0x7.ffffffffffffcp+104, 0x0p+0},
    {0x1p+0, 0x4p+60, 0x1p+0},
    {0x1.000002p+0, 0x1p+24, 0x7.63991f6e05318p+0},
    {0xap+0, -0x1.342p+12, 0x0p+0},
    {-0x4p-128, 0xf.fffffp+20, -0x0p+0},
    {-0x0p+0, 0x3.fffffcp+52, 0x0p+0},
    {-0xf.fffffp+124, -0x3p+0, -0x1.000003000006p-384},
    {0x1p+4, 0x4p-4, 0x2p+0},
    {-0x4p-1024, 0x1.fffffep+24, 0x0p+0},
    {0xf.d70a3p-4, -0x4p-1076, 0x1p+0},
    {-0x8p-4, 0x8p+104, 0x0p+0},
    {-0x8p-972, -0x1.fffffep+24, kInfinity},
    {0x1.0000000000001p+0, -0x6p+0, 0xf.fffffffffffap-4},
    {-0xf.ffffffffffff8p+1020, -0x3.fffffcp+104, 0x0p+0},
    {-0x0p+0, 0x8p-152, 0x0p+0},
    {-0xf.ffffffffffff8p+1020, 0x3.fffffcp+112, kInfinity},
    {0x0p+0, 0x2p+52, 0x0p+0},
    {-0x0p+0, 0x2p+112, 0x0p+0},
    {0xf.ffffffffffff8p-4, 0x2.468acf13579bep+76, 0x0p+0},
    {-0x1p+0, -0x1.fffffffffffffp+52, -0x1p+0},
    {-0xf.fffffp-4, 0x3.e8p+8, 0xf.ffc18079f2218p-4},
    {-0x2p+0, 0x7.fffff8p+104, kInfinity},
    {0x1p+0, -0x2.468acf13579bep+60, 0x1p+0},
    {-0xf.ffffffffffff8p+1020, -0xf.ffffffffffff8p+1020, 0x0p+0},
    {0x7.fffb8p-4, 0x3.fffp+12, 0x0p+0},
    {0x2p+0, 0x4p+0, 0x1p+4},
    {-0x0p+0, 0x4p+112, 0x0p+0},
    {0x2p+0, -0x3.fe4p+8, 0x3.5d13f32b5a75cp-1024},
    {-0xf.ffffffffffff8p-4, -0x2.468acf13579bep+76, kInfinity},
    {-0x8p-972, -0x3.ffffffffffffep+104, kInfinity},
    {0xf.fffffp-4, -0x4.8d159e26af37cp+124, kInfinity},
    {0x1.0000000000001p+0, -0x1p+0, 0xf.ffffffffffffp-4},
    {-0xf.fffffp+124, -0x2p+64, 0x0p+0},
    {-0xf.ffffffffffff8p+1020, -0x1.fffffffffffffp+112, 0x0p+0},
    {0x0p+0, 0x4p+104, 0x0p+0},
    {0xf.fffffp+124, -0x5.b5b648p+0, 0x2.35bc23fdfc30cp-732},
    {-0x4p-128, -0x7.fffff8p+104, kInfinity},
    {-0xap+0, -0x0p+0, 0x1p+0},
    {0x1.0000000000001p+0, -0x2.468acf13579bep+60, 0xb.deabd7ffdc338p-844},
    {0x1.0000000000001p+0, -0x1.234566p+76, 0x0p+0},
    {-0x4p-128, 0x1.fffffep+52, 0x0p+0},
    {-0x0p+0, 0x4p+104, 0x0p+0},
    {-0x2p+0, 0x2p+64, kInfinity},
    {-0x1.0000000000001p+0, -0x2.468adp+60, 0xb.dea0deefbe41p-844},
    {-0xf.fffffp-4, -0x4.8d15ap+60, kInfinity},
    {-0x4p-1076, -0x4p+0, kInfinity},
    {-0x1.000002p+0, 0x2.468accp+124, kInfinity},
    {-0x1p-64, -0x1.01p+8, -kInfinity},
    {0xf.d70a3p-4, 0x4p-1076, 0x1p+0},
    {-0x8p-972, 0x7.fffff8p+104, 0x0p+0},
    {-0x4p-128, 0xf.ffffffffffff8p+60, 0x0p+0},
    {-0x8p-4, 0x7.ep+4, 0x4p-128},
    {0x1p+0, 0x1p+0, 0x1p+0},
    {-0xf.fffffp+124, -0x1.5c74e09fee5p+56, 0x0p+0},
    {-0x4p-1024, -0x3.ffffffffffffep+112, kInfinity},
    {0x1.000002p+0, 0x2.468acf13579bcp+124, kInfinity},
    {-0x8p-972, -0x1.fffffffffffffp+64, kInfinity},
    {0x1p+0, 0x2p+0, 0x1p+0},
    {-0x4p-128, -0x1.fffffep+24, kInfinity},
    {-0xf.fffffp-4, -0x4.8d159e26af37cp+60, kInfinity},
    {0xf.d70a3d70a3d78p-4, 0x4p-1076, 0x1p+0},
    {-0xf.ffffffffffff8p+1020, -0x4p+52, 0x0p+0},
    {-0x1.000002p+0, -0x2.468adp+60, 0x0p+0},
    {0x7.fff98p-4, 0x7.ep+4, 0x3.fe66d130450f6p-128},
    {-0xf.ffffffffffff8p+1020, -0x8p+104, 0x0p+0},
    {0x0p+0, 0x4p-1076, 0x0p+0},
    {0x1.000002p+0, -0x2.468acf13579bcp+124, 0x0p+0},
    {-0x2p+512, 0x3p+0, -kInfinity},
    {-0xf.fffffp-4, -0x4.8d159e26af378p+124, kInfinity},
    {-0xf.fffffp+124, 0xf.fffffp+124, kInfinity},
    {-0x0p+0, 0x1p+24, 0x0p+0},
    {0x1p+0, 0x4.8d159e26af378p+124, 0x1p+0},
    {0x1.000002p+0, 0x4p+0, 0x1.000008000018p+0},
    {0x1p+0, -0x4.8d1598p+124, 0x1p+0},
    {0xf.ffffffffffff8p-4, 0x4.8d159e26af37cp+124, 0x0p+0},
    {-0x8p-972, -0x1.fffffep+52, kInfinity},
    {0x1.0000000000001p+0, 0x2.468acf13579bep+60, 0x1.5913bfacf48a3p+840},
    {-0x4p-128, -0x4p+104, kInfinity},
    {-0xf.ffffffffffff8p+1020, 0x1.fffffffffffffp+64, kInfinity},
    {-0x4p-1024, 0x4p+112, 0x0p+0},
    {-0x8p-4, 0x1.fffffep+52, 0x0p+0},
    {-0x8p-4, 0x2p+112, 0x0p+0},
    {0x1.028f5ep+0, 0x8p-152, 0x1p+0},
    {-0x2p+0, 0x1.fffffffffffffp+64, kInfinity},
    {-0x8p-4, 0x1.fffffep+64, 0x0p+0},
    {-0x4p-128, -0x1.fffffep+112, kInfinity},
    {-0x4p-1024, 0x7.ffffffffffffcp+104, 0x0p+0},
    {0x0p+0, 0xb.1999ap+0, 0x0p+0},
    {0xf.ffffffffffff8p-4, -0x4.8d1598p+124, kInfinity},
    {0x8p-4, 0x3.c96p+8, 0x6.2b39508aa836cp-972},
    {0xap+0, -0x1p+0, 0x1.999999999999ap-4},
    {-0x8p-4, 0x1.fffffep+24, 0x0p+0},
    {-0x4p-128, -0x2p+112, kInfinity},
    {-0x4p-1024, -0x7.fffff8p+104, kInfinity},
    {0xf.fffffp+124, 0xf.fffffp+124, kInfinity},
    {-0x2.00004p+0, -0x7.ep+4, 0x3.ffc101f405952p-128},
    {-0xf.ffffffffffff8p+1020, -0xf.fffffp+20, -0x0p+0},
    {0xf.ffffffffffff8p-4, -0x4.8d159e26af378p+124, kInfinity},
    {-0x2p+0, -0x2p+64, 0x0p+0},
    {-0x2.0cp+4, -0x0p+0, 0x1p+0},
    {0x1.000002p+0, 0x1.23456789abcdep+76, kInfinity},
    {0x2p+0, -0x7.eap+4, 0x2.97fb5aa6c544ep-128},
    {0xf.fffffp-4, 0x2.468acf13579bep+76, 0x0p+0},
    {-0x1.0000000000001p+0, -0x2.468adp+124, 0x0p+0},
    {0x2p+0, -0x3.fff2p+12, 0x0p+0},
    {-0x1p+0, 0x2.468accp+76, 0x1p+0},
    {0xap+0, -0x7p+0, 0x1.ad7f29abcaf48p-24},
    {-0xf.fffffp+124, -0x4p+52, 0x0p+0},
    {-0x1p+0, -0x2.468acf13579bcp+76, 0x1p+0},
    {-0x2.00004p+0, -0x3.ffep+12, 0x0p+0},
    {-0x2p+0, 0x7.ffffffffffffcp+104, kInfinity},
    {0x1.0000000000001p+0, 0x2.468accp+124, kInfinity},
    {-0x4p-128, 0x2p+64, 0x0p+0},
    {0x1.0000000000001p+0, 0x3p+0, 0x1.0000000000003p+0},
    {0xf.fffffp-4, -0x5p+0, 0x1.00000500000fp+0},
    {-0x1p+0, -0x2.468adp+76, 0x1p+0},
    {-0xf.ffffffffffff8p+1020, 0xf.fffffp+20, -kInfinity},
    {0x1.000002p+0, -0x7p+0, 0xf.ffff200007p-4},
    {0x2.0000ep+0, -0x3.c9p+8, 0x7.f2cb750181ad4p-972},
    {0xf.ffffffffffff8p-4, 0x4p+0, 0xf.fffffffffffep-4},
    {-0xf.fffffp-4, -0x2.468acf13579bep+76, kInfinity},
    {-0x8p-972, -0x3.fffffcp+104, kInfinity},
    {0x2.0000ep+0, -0x3.fep+8, 0x3.f90997da55b98p-1024},
    {0x8p-4, 0x3.ffecp+12, 0x0p+0},
    {0x2.00006p+0, -0x3.fep+8, 0x3.fd029ee0676e4p-1024},
    {-0x4p-128, 0x1p+64, 0x0p+0},
    {-0x4p-1076, -0x2p+0, kInfinity},
    {0x2p+0, -0x7.e8p+4, 0x2.d413cccfe779ap-128},
    {0x0p+0, 0x0p+0, 0x1p+0},
    {0x0p+0, 0xf.fffffp+60, 0x0p+0},
    {-0x8p-4, -0x3.fffffcp+104, kInfinity},
    {0xf.d70a3d70a3d7p-4, 0x8p-152, 0x1p+0},
    {0xf.ffffffffffff8p-4, -0x4.8d1598p+60, 0x1.590f9a6586a17p+840},
    {0x8p-4, 0x3.ffe4p+12, 0x0p+0},
    {-0x0p+0, -0x0p+0, 0x1p+0},
    {-0x1p+0, -0x7.fffff8p+104, 0x1p+0},
    {0xf.fffffp-4, 0x2.468accp+76, 0x0p+0},
    {-0xf.fffffp+124, 0xf.ffffffffffff8p+1020, kInfinity},
    {0xf.ffffffffffff8p+1020, 0x8p-152, 0x1p+0},
    {0xf.fffffp+124, 0xcp-4, 0xf.fffff3fffffe8p+92},
    {0xf.ffffffffffff8p-4, -0x3p+0, 0x1.0000000000002p+0},
    {0x2.f58f8p+4, 0x1.7p+4, 0xf.fffff29cf02fp+124},
    {-0x2p+0, -0x3.ffffffffffffep+52, 0x0p+0},
    {-0x4p-128, 0x3.ffffffffffffep+52, 0x0p+0},
    {0x8p-4, 0x3.fffep+12, 0x0p+0},
    {0xf.fffffp-4, -0x3.e8p+8, 0x1.0003e807a31dfp+0},
    {0x8p-152, -0x4p-1076, 0x1p+0},
    {0x2p+0, -0x7.ecp+4, 0x2.60dfc14636e2ap-128},
    {0x1.000002p+0, 0x6p+0, 0x1.00000c00003cp+0},
    {0x0p+0, 0x3.fffffcp+104, 0x0p+0},
    {-0x1p+0, 0x2.468accp+124, 0x1p+0},
    {-0x4p-1024, -0x3.ffffffffffffep+104, kInfinity},
    {-0x8p-972, 0x3.fffffcp+52, 0x0p+0},
    {0x1.0000000000001p+0, 0x2.468accp+60, 0x1.590f9a65867cap+840},
    {0x1p-72, 0x0p+0, 0x1p+0},
    {-0x2.f58f8p+4, 0x1.7p+4, -0xf.fffff29cf02fp+124},
    {-0xf.fffffp+124, 0x1.fffffffffffffp+112, kInfinity},
    {-0x8p-972, -0x8p+104, kInfinity},
    {0x2.00002p+0, -0x3.ffep+12, 0x0p+0},
    {-0xf.fffffp+124, 0x1.fffffep+52, kInfinity},
    {0x1p+0, 0x2.468acf13579bcp+76, 0x1p+0},
    {0x2.00058p+0, -0x3.fep+8, 0x3.d503df508fb8p-1024},
    {0x1.0000000000001p+0, 0x2.468acf13579bcp+124, kInfinity},
    {-0x0p+0, 0x4p+0, 0x0p+0},
    {-0x2p+0, -0xf.fffffp+20, -0x0p+0},
    {0xf.ffffffffffff8p-4, -0x7p+0, 0x1.0000000000004p+0},
    {-0x2p+32, 0x5p+0, -0x2p+164},
    {-0x1p+0, -0x3.ffffffffffffep+104, 0x1p+0},
    {-0xf.fffffp+124, -0x2p+52, 0x0p+0},
    {0xf.ffffffffffff8p-4, 0x4.8d1598p+60, 0xb.ded059d22e418p-844},
    {-0x4p-128, 0xf.fffffp+124, 0x0p+0},
    {-0x2p+0, -0x1.fffffep+112, 0x0p+0},
    {-0xf.fffffp+124, 0x7.ffffffffffffcp+104, kInfinity},
    {0x1p+0, 0x2.468acf13579bcp+124, 0x1p+0},
    {-0x8p-972, -0x7.fffff8p+104, kInfinity},
    {0xap+0, -0x1p+72, 0x0p+0},
    {-0xf.fffffp+124, -0x1.fffffffffffffp+52, -0x0p+0},
    {-0x2p+0, -0x3.fffffcp+52, 0x0p+0},
    {0x3.3b2e4p+88, 0xb.6p+4, kInfinity},
    {-0xf.ffffffffffff8p+1020, -0x7.fffff8p+104, 0x0p+0},
    {0xf.ffffffffffff8p-4, 0x7p+0, 0xf.fffffffffffc8p-4},
    {-0xf.ffffffffffff8p+1020, -0x1.fffffep+52, 0x0p+0},
    {-0x8p-516, -0x5p+0, -kInfinity},
    {-0xf.ffffffffffff8p+1020, -0x3.ffffffffffffep+112, 0x0p+0},
    {-0x1p+0, 0x2p+112, 0x1p+0},
    {0xf.fffffp+124, 0x1.8p+0, 0xf.ffffe8000006p+188},
    {0x1p+0, -0x1.234566p+76, 0x1p+0},
    {-0x7.fffap-4, 0x3.ffep+12, 0x0p+0},
    {0x2p+0, -0x3.feap+8, 0x2.97fb5aa6c545p-1024},
    {-0xf.fffffp-4, -0xap+0, 0x1.00000a000037p+0},
    {-0xf.ffffffffffff8p-4, 0x2.468adp+76, 0x0p+0},
    {0x1.000002p+0, -0x5p+0, 0xf.ffff600003cp-4},
    {-0x8p-4, 0x7.fffff8p+104, 0x0p+0},
    {-0x4p-1024, -0x2p+112, kInfinity},
    {-0xf.ffffffffffff8p+1020, 0x1.fffffffffffffp+52, -kInfinity},
    {-0x1.0000000000001p+0, -0x2.468accp+60, 0xb.ded059d22f858p-844},
    {0xf.fffffp-4, 0x6p+0, 0xf.ffffa00000fp-4},
    {-0x4p-1024, -0x1.fffffffffffffp+64, kInfinity},
    {0xf.fffffp-4, 0x2p+0, 0xf.ffffe000001p-4},
    {-0x4p-28, -0x5p+0, -0x4p+128},
    {0xf.ffffffffffff8p-4, 0x4.8d1598p+124, 0x0p+0},
    {-0x7.fffap-4, 0x3.c9p+8, -0x7.e96a15be4c05p-972},
    {0x1p+0, 0x8p+60, 0x1p+0},
    {-0xf.fffffp+124, 0x7.fffff8p+104, kInfinity},
    {0x1.000002p+0, 0x5p+0, 0x1.00000a000028p+0},
    {0x0p+0, 0x1.bp+4, 0x0p+0},
    {0x8p-4, 0x3.c9cp+8, 0x4.c1bf828c6dc54p-972},
    {-0x1p+0, -0x2.468acf13579bep+124, 0x1p+0},
    {0x1.000002p+0, 0x1p+0, 0x1.000002p+0},
    {-0xf.fffffp+124, -0x8p+104, 0x0p+0},
    {-0xf.fffffp+124, 0xf.fffffp+60, kInfinity},
    {0x2.000582p+0, -0x3.fep+8, 0x3.d4f49333bc2bcp-1024},
    {-0xf.fffffp-4, -0x3.e8p+8, 0x1.0003e807a31dfp+0},
    {-0xf.ffffffffffff8p+1020, 0x3.ffffffffffffep+112, kInfinity},
    {0x1p+0, -0x2.468adp+76, 0x1p+0},
    {-0x1p+0, -0x2.468adp+60, 0x1p+0},
    {-0xf.ffffffffffff8p+1020, -0x2p+64, 0x0p+0},
    {-0xf.ffffffffffff8p+1020, -0x2p+52, 0x0p+0},
    {0x2.0000ap+0, -0x7.ep+4, 0x3.ff628c34c13e8p-128},
    {-0x2.00008p+0, -0x3.fep+8, 0x3.fc03fdd63fcccp-1024},
    {-0x1p+0, 0x7.ffffffffffffcp+104, 0x1p+0},
    {0x1p+0, 0x3p+0, 0x1p+0},
    {-0xf.fffffp+124, 0x4p+112, kInfinity},
    {-0x1.0000000000001p+0, -0x1.234566p+76, 0x0p+0},
    {-0x4p-1024, 0x2p+64, 0x0p+0},
    {0x8p-4, 0x3.c92p+8, 0x7.5606373ee921cp-972},
    {-0x8p-972, 0x1.fffffep+52, 0x0p+0},
    {-0xf.ffffffffffff8p+1020, -0x4p+112, 0x0p+0},
    {-0xf.fffffp-4, 0xap+0, 0xf.ffff600002dp-4},
    {-0x8p-972, -0x4p+112, kInfinity},
    {0xap+0, 0x1.342p+12, kInfinity},
    {0xf.fffffp-4, 0x4p+28, 0xc.b4e8a2f3c38e8p-96},
    {0x2p+0, -0x7.e2p+4, 0x3.ab031b9f7490ep-128},
    {-0x7.fffap-4, 0x3.fffp+12, -0x0p+0},
    {-0x4p-344, -0x5p+0, -kInfinity},
    {-0xf.fffffp-4, 0x1p+24, 0x5.e2d58a99d106p-4},
    {0x4p-1076, 0x8p-152, 0x1p+0},
    {-0x8p-972, 0xf.fffffp+60, 0x0p+0},
    {0xf.fffffp-4, -0xap+0, 0x1.00000a000037p+0},
    {-0x1p+0, 0x1.fffffffffffffp+52, -0x1p+0},
    {0x1.430d4cp+0, 0x5.0e462p+4, 0x8.df24532d4b7d8p+24},
    {-0x8p-972, -0x1.fffffep+64, kInfinity},
    {-0x8p-4, 0x3.fffffcp+52, 0x0p+0},
    {0xf.fffffp-4, -0x4p+28, 0x1.4259ab1a8c765p+92},
    {-0x1p+0, -0x2.468acf13579bep+60, 0x1p+0},
    {0x1p+0, 0x5p+0, 0x1p+0},
    {0x2.0000ap+0, -0x3.fep+8, 0x3.fb059c5c705d8p-1024},
    {-0x1p+0, 0xf.fffffp+124, 0x1p+0},
    {-0x1.000002p+0, 0x1.23456789abcdep+76, kInfinity},
    {-0x4p-1024, -0x8p+104, kInfinity},
    {-0x1p+0, -0x1p+64, 0x1p+0},
    {-0x4p-1024, 0x1p+0, -0x4p-1024},
    {-0xf.ffffffffffff8p+1020, 0x2p+64, kInfinity},
    {0x2.00006p+0, -0x7.ep+4, 0x3.ffa1846500d7cp-128},
    {0x7.fff98p-4, 0x3.fep+8, 0x3.f31b6f02e5c24p-1024},
    {-0x1p+0, -0x4p+112, 0x1p+0},
    {-0xf.fffffp+124, -0xf.ffffffffffff8p+1020, 0x0p+0},
    {0x1p+0, -0x2.468adp+60, 0x1p+0},
    {0x2p+0, -0x3.ffeap+12, 0x0p+0},
    {0xf.fffffp-4, -0x1p+24, 0x2.b7e152be7b972p+0},
    {-0x4p-128, 0x1p+0, -0x4p-128},
    {0xap+0, -0x1.341p+12, 0x0p+0},
    {0x0p+0, 0x2p+0, 0x0p+0},
    {-0xf.fffffp+124, 0x2p+64, kInfinity},
    {-0xf.fffffp-4, 0x2.468accp+76, 0x0p+0},
    {0x1p+0, 0x2.468adp+76, 0x1p+0},
    {-0x7.fffbp-4, 0x7.ep+4, 0x3.fec5300bd6ae2p-128},
    {0x8p-4, 0x3.ffe6p+12, 0x0p+0},
    {-0x4p-1076, -0x5p+0, -kInfinity},
    {0x8p-4, 0x3.fffap+12, 0x0p+0},
    {-0x4p-1024, 0x8p+104, 0x0p+0},
    {0x1p+0, -0x4.8d159e26af37cp+124, 0x1p+0},
    {-0x8p-972, 0x8p+104, 0x0p+0},
    {0x3.3b2e3c9fd0804p+88, -0xb.6p+4, 0x0p+0},
    {0x1.0000000000001p+0, 0x1.23456789abcdep+76, kInfinity},
    {-0x2.0000cp+0, -0x3.fffp+12, -0x0p+0},
    {-0x7.fff9p-4, 0x3.c9p+8, -0x7.e5aca4f5b1c68p-972},
    {-0x1p+0, 0x4.8d15ap+124, 0x1p+0},
    {-0x2p+0, 0xf.fffffp+124, kInfinity},
    {0x2p+0, -0x3.feep+8, 0x2.2e57078faa2f4p-1024},
    {-0x8p-4, -0xf.ffffffffffff8p+1020, kInfinity},
    {-0x1p+0, -0x8p+104, 0x1p+0},
    {-0x2p+0, 0x7.fp+4, -0x8p+124},
    {0x2.0000ap+0, -0x3.c9p+8, 0x7.f68f1802269fp-972},
    {-0xf.ffffffffffff8p+1020, 0x3.fffffcp+104, kInfinity},
    {-0xf.fffffp-4, -0x2.468adp+76, kInfinity},
    {-0x4p-1024, 0xf.ffffffffffff8p+1020, 0x0p+0},
    {-0xf.fffffp-4, -0x4.8d1598p+60, kInfinity},
    {0xf.fffffp-4, 0xap+0, 0xf.ffff600002dp-4},
    {-0x2p+0, 0xf.fffffp+20, -kInfinity},
    {-0x2.0000cp+0, -0x3.ffep+12, 0x0p+0},
    {-0x8p+40, 0x3p+0, -0x2p+128},
    {-0xf.ffffffffffff8p+1020, 0x1.fffffep+64, kInfinity},
    {-0x4p-1024, 0x7.fffff8p+104, 0x0p+0},
    {0x1.0000000000001p+0, 0x4p+0, 0x1.0000000000004p+0},
    {0xap+0, -0xf.ffffffffffff8p+1020, 0x0p+0},
    {0xf.ffffffffffff8p+1020, 0xcp-4, 0xf.ffffffffffff8p+764},
    {-0x1p+0, -0xf.ffffffffffff8p+60, 0x1p+0},
    {-0x1p+0, 0xf.ffffffffffff8p+1020, 0x1p+0},
    {-0xf.fffffp+124, -0x3.ffffffffffffep+112, 0x0p+0},
    {0xf.d70a3d70a3d7p-4, -0x4p-1076, 0x1p+0},
    {0x7.fffa8p-4, 0x3.c9p+8, 0x7.eb4977f1b8b64p-972},
    {-0x2p+0, 0xf.ffffffffffff8p+60, kInfinity},
    {-0x8p-4, -0x2p+112, kInfinity},
    {-0x7.fff9p-4, 0x3.ffep+12, 0x0p+0},
    {0x7.fffa8p-4, 0x3.ffep+12, 0x0p+0},
    {0x1.0000000000001p+0, -0x2.468adp+124, 0x0p+0},
    {-0x8p-4, -0x1p+64, kInfinity},
    {0xf.ffffffffffff8p-4, 0x5p+0, 0xf.fffffffffffd8p-4},
    {-0x1.a64503155bc1p+444, -0x1.5c74e2p+56, 0x0p+0},
    {-0x4p-1024, -0x1.fffffep+24, kInfinity},
    {-0x8p-4, -0x3.fffffcp+52, kInfinity},
    {-0xf.ffffffffffff8p+1020, -0x1.fffffffffffffp+64, 0x0p+0},
    {-0xf.fffffp+124, 0x1.fffffep+64, kInfinity},
    {-0x4p-1024, -0x2p+0, kInfinity},
    {0xap+0, -0x2p+0, 0x2.8f5c28f5c28f6p-8},
    {0x1.0000000000001p+0, 0x2.468adp+124, kInfinity},
    {0x1p+0, 0x4p+0, 0x1p+0},
    {-0x2p+0, 0x1.fffffffffffffp+52, -kInfinity},
    {-0xf.fffffp+124, 0x3.fffffcp+112, kInfinity},
    {-0x4p-128, 0x7.ffffffffffffcp+104, 0x0p+0},
    {-0x8p-4, -0xf.fffffp+20, -kInfinity},
    {-0x8p-36, -0x5p+0, -0x2p+164},
    {-0x8p-972, -0xf.fffffp+20, -kInfinity},
    {-0x8p-4, -0x2p+64, kInfinity},
    {-0x1.000002p+0, 0x2.468adp+60, kInfinity},
    {-0x2p+0, 0x7.ep+4, 0x4p+124},
    {-0x2p+0, -0x8p+104, 0x0p+0},
    {0xf.ffffffffffff8p-4, 0x3p+0, 0xf.fffffffffffe8p-4},
    {-0xf.fffffp+124, 0x2p+52, kInfinity},
    {-0xf.ffffffffffff8p+1020, 0xf.ffffffffffff8p+60, kInfinity},
    {-0x1p+0, 0x1.234566p+76, 0x1p+0},
    {0x2p+0, -0x3.fff6p+12, 0x0p+0},
    {-0xf.fffffp+124, 0x4p+52, kInfinity},
    {-0x8p-972, -0x1.fffffep+112, kInfinity},
    {-0x1p+0, 0x1.fffffffffffffp+112, 0x1p+0},
    {-0x4p-1024, 0x3.ffffffffffffep+104, 0x0p+0},
    {0x0p+0, 0xb.19999999999ap+0, 0x0p+0},
    {0xap+0, -0x4p+0, 0x6.8db8bac710cb4p-16},
    {-0x4p-1024, -0x1.fffffffffffffp+52, -kInfinity},
    {-0x1p+0, 0x2.468adp+124, 0x1p+0},
    {0x2p+0, -0x1.86ap+16, 0x0p+0},
    {-0xf.ffffffffffff8p+1020, 0x2p+52, kInfinity},
    {-0xf.ffffffffffff8p+1020, -0x2p+112, 0x0p+0},
    {-0x1.000002p+0, -0x2.468adp+124, 0x0p+0},
    {-0x1p+0, 0x7.fffff8p+104, 0x1p+0},
    {-0x8p-4, 0xf.fffffp+60, 0x0p+0},
    {-0x4p-128, -0x2p+52, kInfinity},
    {-0x4p-128, -0x3p+0, -0x4p+376},
    {-0xf.fffffp-4, -0x4.8d1598p+28, 0x2.13780c1d4b144p+104},
    {-0x0p+0, 0xf.ffffffffffff8p+1020, 0x0p+0},
    {0x0p+0, 0x1p+24, 0x0p+0},
    {-0x8p-972, -0x3.fffffcp+112, kInfinity},
    {-0x8p-972, 0x1p+64, 0x0p+0},
    {0x1.000002p+0, -0x2.468adp+124, 0x0p+0},
    {-0x8p-972, -0x1.fffffffffffffp+52, -kInfinity},
    {-0x4p-128, -0x2p+64, kInfinity},
    {-0x2p+0, -0xf.ffffffffffff8p+1020, 0x0p+0},
    {0x8p-4, 0x3.fe8p+8, 0x2.d413cccfe7798p-1024},
    {-0x1.0000000000001p+0, 0x2.468acf13579bcp+124, kInfinity},
    {-0x8p-4, 0xf.fffffp+20, -0x0p+0},
    {0x2p+0, -0x3.fe4e8p+8, 0x3.3bed4179f82bcp-1024},
    {-0x4p-1024, 0x1.fffffep+112, 0x0p+0},
    {0x1.028f5c28f5c29p+0, 0x4p-1076, 0x1p+0},
    {-0x8p-68, -0x3p+0, -0x8p+192},
    {-0x8p-972, 0x2p+52, 0x0p+0},
    {-0x1.000002p+0, -0x1.23456789abcdfp+76, 0x0p+0},
    {0xf.ffffffffffff8p-4, -0x5p+0, 0x1.0000000000003p+0},
    {0x0p+0, 0xf.fffffp+20, 0x0p+0},
    {-0x8p-972, -0x2p+0, kInfinity},
    {0x2p+0, -0x3.ffeep+12, 0x0p+0},
    {-0xf.ffffffffffff8p-4, 0x2.468acf13579bep+76, 0x0p+0},
    {-0x8p-972, 0xf.fffffp+20, -0x0p+0},
    {-0x1p+0, -0x2.468accp+60, 0x1p+0},
    {-0x0p+0, 0x7.ffffffffffffcp+104, 0x0p+0},
    {-0x0p+0, 0xbp+0, -0x0p+0},
    {0xf.ffffffffffff8p-4, 0x4.8d159e26af378p+124, 0x0p+0},
    {0x1.000002p+0, -0x1.23456789abcdfp+76, 0x0p+0},
    {0xf.fffffp-4, 0x2.468adp+76, 0x0p+0},
    {0x1p+0, 0x2.468acf13579bep+76, 0x1p+0},
    {0x1.000002p+0, -0x2.468acf13579bep+124, 0x0p+0},
    {0xf.fffffp-4, -0x2.468acf13579bep+76, kInfinity},
    {-0x1.0000000000001p+0, 0x2.468accp+124, kInfinity},
    {0x2.00002p+0, -0x7.ep+4, 0x3.ffe0807d02b2ap-128},
    {0x0p+0, 0xbp+0, 0x0p+0},
    {-0x2p+0, 0x1.fffffffffffffp+112, kInfinity},
    {-0x8p-4, 0x4p+112, 0x0p+0},
    {-0x4p-128, 0x1.fffffffffffffp+112, 0x0p+0},
    {-0x0p+0, 0x1.fffffffffffffp+52, -0x0p+0},
    {0x1p+0, -0x6p+0, 0x1p+0},
    {-0x4p-128, -0xf.ffffffffffff8p+1020, kInfinity},
    {-0x4p-1024, -0x3p+0, -kInfinity},
    {-0x0p+0, 0x3.ffffffffffffep+112, 0x0p+0},
    {-0x1p+0, 0x1.fffffep+24, 0x1p+0},
    {-0x4p-128, 0x4p+104, 0x0p+0},
    {-0x2p+0, 0x8p+104, kInfinity},
    {-0x2p+256, 0x4p+0, kInfinity},
    {-0xf.fffffp+124, 0xf.fffffp+20, -kInfinity},
    {-0x1.0000000000001p+0, 0x2.468acf13579bep+60, 0x1.5913bfacf48a3p+840},
    {-0x1p+0, 0x2p+64, 0x1p+0},
    {0xf.d70a3d70a3d78p-4, -0x8p-152, 0x1p+0},
    {-0x2p+0, -0x7.fp+4, -0x2p-128},
    {0x1.000002p+0, -0x1.23456789abcdep+76, 0x0p+0},
    {-0xf.ffffffffffff8p-4, -0x4.8d1598p+124, kInfinity},
    {-0x1.0000000000001p+0, 0x1.234568p+76, kInfinity},
    {-0xf.ffffffffffff8p+1020, -0x1.fffffep+24, 0x0p+0},
    {-0xf.fffffp-4, -0x6.4p+4, 0x1.0000640013bap+0},
    {-0xf.fffffp-4, -0x4.8d15ap+124, kInfinity},
    {0x1p+0, -0x1.234568p+76, 0x1p+0},
    {-0x4p-1024, 0xf.fffffp+124, 0x0p+0},
    {-0x8p-4, -0xf.fffffp+124, kInfinity},
    {0x8p-4, 0x3.fe4p+8, 0x3.5d13f32b5a75cp-1024},
    {-0x2p+0, 0x2p+112, kInfinity},
    {0x3.3b2e3c9fd0802p+88, -0xb.6p+4, 0x0p+0},
    {-0x2.00004p+0, -0x3.fffp+12, -0x0p+0},
    {-0x8p-972, 0x2p+0, 0x0p+0},
    {0xf.fffffp-4, -0x4.8d159e26af37cp+60, kInfinity},
    {0x1p+0, -0x8p-152, 0x1p+0},
    {-0x1.0000000000001p+0, -0x2.468accp+124, 0x0p+0},
    {0x0p+0, 0x1.fffffep+52, 0x0p+0},
    {-0xf.fffffp-4, 0x4.8d159e26af37cp+60, 0x0p+0},
    {-0x0p+0, 0x1.fffffep+24, 0x0p+0},
    {0x1.028f5cp+0, -0x8p-152, 0x1p+0},
    {-0x2p+0, 0xf.ffffffffffff8p+1020, kInfinity},
    {-0x1.000002p+0, -0x2.468accp+124, 0x0p+0},
    {-0x8p-972, -0x3.ffffffffffffep+52, kInfinity},
    {-0xf.ffffffffffff8p+1020, 0x1.fffffep+52, kInfinity},
    {0x0p+0, 0x1p+0, 0x0p+0},
    {-0x4p-128, 0x1.fffffep+64, 0x0p+0},
    {-0x8p-4, 0x4p+52, 0x0p+0},
    {-0x8p-68, -0x2p+0, 0x4p+128},
    {-0x8p-4, -0x4p+112, kInfinity},
    {-0x2p+0, 0x3.ffffffffffffep+52, kInfinity},
    {-0x8p-4, 0x7.fp+4, -0x2p-128},
    {-0x4p-344, -0x3p+0, -kInfinity},
    {-0x8p-972, 0x1.fffffep+64, 0x0p+0},
    {-0x2.0000cp+0, -0x3.fep+8, 0x3.fa077a63170b4p-1024},
    {0x1p+64, 0x2p-4, 0x1p+8},
    {0x8p-4, 0x7.e4p+4, 0x3.5d13f32b5a75ap-128},
    {-0x8p-972, 0x1.fffffffffffffp+52, -0x0p+0},
    {-0x0p+0, 0x1.fffffffffffffp+64, 0x0p+0},
    {-0x0p+0, 0x1p+64, 0x0p+0},
    {-0x2p+0, 0x3.fffffcp+112, kInfinity},
    {-0x4p-128, 0x1.fffffffffffffp+64, 0x0p+0},
    {0x1.8p+0, 0x1.08p+0, 0x1.84e58377727acp+0},
    {0x0p+0, 0x8p-152, 0x0p+0},
    {-0xf.ffffffffffff8p+1020, -0x3.fffffcp+52, 0x0p+0},
    {0x8p-4, 0x3.c98p+8, 0x5.a827999fcef34p-972},
    {0xf.ffffffffffff8p-4, -0x4.8d159e26af37cp+124, kInfinity},
    {-0x1.a64503155bc1p+444, -0x1.5c74e09fee5p+56, 0x0p+0},
    {-0x8p-972, 0x4p+112, 0x0p+0},
    {-0x1p+0, 0x2.468adp+76, 0x1p+0},
    {-0x4p-1024, -0x2p+52, kInfinity},
    {-0x8p-972, 0x3.ffffffffffffep+104, 0x0p+0},
    {-0x8p-972, -0x2p+64, kInfinity},
    {0x1p+0, -0x2.468accp+60, 0x1p+0},
    {-0xf.fffffp+124, 0x8p+104, kInfinity},
    {-0x7.fffap-4, 0x7.ep+4, 0x3.fe86452e5f2p-128},
    {0xf.fffffp-4, -0x7p+0, 0x1.00000700001cp+0},
    {-0x1p+0, 0x1.23456789abcdfp+76, 0x1p+0},
    {0x1.000002p+0, 0x2p+0, 0x1.000004000004p+0},
    {-0x0p+0, 0x4p+52, 0x0p+0},
    {-0x1p+0, 0x2.468acf13579bcp+124, 0x1p+0},
    {-0x8p-4, 0x1.fffffffffffffp+64, 0x0p+0},
    {-0x1p+0, -0x1.fffffep+112, 0x1p+0},
    {-0x4p-1024, 0x2p+112, 0x0p+0},
    {-0x0p+0, 0x1.fffffep+64, 0x0p+0},
    {-0x4p-1024, 0x1.fffffffffffffp+64, 0x0p+0},
    {0x1.000002p+0, -0x4p+0, 0xf.ffff8000028p-4},
    {-0x1.a64503155bc0fp+444, -0x1.5c74ep+56, 0x0p+0},
    {-0x1p+0, -0x3.fffffcp+112, 0x1p+0},
    {-0x1.000002p+0, 0xf.ffffffffffff8p+1020, kInfinity},
    {-0x7.fff9p-4, 0x3.fep+8, 0x3.f21f452c96b1cp-1024},
    {-0xf.ffffffffffff8p+1020, 0xf.ffffffffffff8p+1020, kInfinity},
    {-0x4p-128, 0xf.fffffp+60, 0x0p+0},
    {-0x4p-128, -0x1.fffffffffffffp+112, kInfinity},
    {-0x1p+0, 0x3.fffffcp+112, 0x1p+0},
    {-0x1.000002p+0, 0x4p+28, 0x1.95e4816b61bdcp+184},
    {-0x8p-972, -0x2p+112, kInfinity},
    {-0x4p-128, -0x3.fffffcp+104, kInfinity},
    {0xf.ffffffffffff8p-4, 0x2.468accp+76, 0x0p+0},
    {-0x1.0000000000001p+0, 0x1.23456789abcdep+76, kInfinity},
    {0xf.d70a4p-4, 0x4p-1076, 0x1p+0},
    {-0x8p-152, -0x2p+0, 0x4p+296},
    {-0xf.ffffffffffff8p+1020, 0x8p+104, kInfinity},
    {0x1p+0, 0x1p+64, 0x1p+0},
    {0xf.ffffffffffff8p-4, -0x4.8d159e26af37cp+60, 0x1.5913bfacf4afp+840},
    {-0x7.fffbp-4, 0x3.c9p+8, -0x7.ed294b7d8ca68p-972},
    {-0x4p-128, -0x3.fffffcp+52, kInfinity},
    {-0xf.ffffffffffff8p+1020, 0x3p+0, -kInfinity},
    {0x8p-4, 0x3.c9ep+8, 0x4.5cae0f1f545ecp-972},
    {-0x8p-152, -0x5p+0, -0x2p+744},
    {0x2p+0, -0x3.c9ep+8, 0x4.5cae0f1f545ecp-972},
    {0x1.0000000000001p+0, -0x2.468acf13579bcp+124, 0x0p+0},
    {-0x1p+0, 0x4.8d159e26af378p+124, 0x1p+0},
    {-0x4p-1024, -0x1.fffffep+112, kInfinity},
    {0x0p+0, 0xf.fffffp+124, 0x0p+0},
    {-0x2p+64, 0x2p+0, 0x4p+128},
    {-0xf.ffffffffffff8p+1020, -0x1.fffffffffffffp+52, -0x0p+0},
    {-0x4p-1024, 0x3.fffffcp+104, 0x0p+0},
    {-0x1p+0, -0x1.fffffffffffffp+64, 0x1p+0},
    {0x1p-72, -0x0p+0, 0x1p+0},
    {0xf.ffffffffffff8p-4, -0x4.8d15ap+60, 0x1.5914feaeb8c2cp+840},
    {-0xf.ffffffffffff8p-4, 0x4.8d159e26af378p+124, 0x0p+0},
    {0x2.0000ep+0, -0x7.ep+4, 0x3.ff2397ec056dp-128},
    {-0xf.fffffp+124, 0x5p+0, -0xf.ffffb00000ap+636},
    {-0x8p-4, -0xf.ffffffffffff8p+60, kInfinity},
    {-0x8p-4, -0x3.ffffffffffffep+104, kInfinity},
    {0xf.fffffp-4, -0x4.8d15ap+124, kInfinity},
    {-0xf.ffffffffffff8p+1020, -0xf.fffffp+124, 0x0p+0},
    {0x0p+0, 0xf.ffffffffffff8p+1020, 0x0p+0},
    {-0x8p-972, -0x3.ffffffffffffep+112, kInfinity},
    {0x2.fa3414de4p+680, 0x1.8p+0, 0x5.232efee410298p+1020},
    {0x1.028f5c28f5c28p+0, -0x8p-152, 0x1p+0},
    {-0x8p-4, -0x7.fp+4, -0x8p+124},
    {-0x4p-1024, 0x1.fffffep+52, 0x0p+0},
    {-0x4p-1024, 0x1.fffffffffffffp+112, 0x0p+0},
    {-0x4p-1024, -0xf.ffffffffffff8p+1020, kInfinity},
    {-0xf.ffffffffffff8p-4, 0x4.8d15ap+124, 0x0p+0},
    {-0xf.ffffffffffff8p+1020, -0x7.ffffffffffffcp+104, 0x0p+0},
    {-0x8p-4, 0x3.fffffcp+104, 0x0p+0},
    {0xf.fffffp-4, -0x4p+0, 0x1.00000400000ap+0},
    {-0x4p-1024, -0x1.fffffep+64, kInfinity},
    {-0xf.fffffp-4, 0x4.8d159e26af378p+124, 0x0p+0},
    {0x2.0000ap+0, -0x3.ffep+12, 0x0p+0},
    {0x1p+0, -0x2.468acf13579bep+124, 0x1p+0},
    {0x7.fff88p-4, 0x3.c9p+8, 0x7.e3ce962b18aecp-972},
    {-0xf.fffffp+124, -0x2p+0, 0x1.000002000003p-256},
    {0x1.000002p+0, 0x2.468accp+60, kInfinity},
    {-0x2p+0, -0x7.ffffffffffffcp+104, 0x0p+0},
    {-0xf.fffffp-4, 0x2.468acf13579bep+76, 0x0p+0},
    {0xf.fffffp-4, -0x6p+0, 0x1.000006000015p+0},
    {0x0p+0, 0xf.ffffffffffff8p+60, 0x0p+0},
    {0x1p+8, 0x8p+0, 0x1p+64},
    {0x1p+0, 0x1.23456789abcdep+76, 0x1p+0},
    {-0x2p+0, -0x1.fffffep+52, 0x0p+0},
    {-0x1p+0, -0x2p+112, 0x1p+0},
    {-0x8p-4, 0x1.fffffffffffffp+52, -0x0p+0},
    {-0xf.fffffp+124, -0x3.ffffffffffffep+52, 0x0p+0},
    {-0x1.a64503155bc1p+444, -0x1.5c74ep+56, 0x0p+0},
    {-0xf.ffffffffffff8p-4, -0x2.468adp+76, kInfinity},
    {-0x0p+0, 0x2p+52, 0x0p+0},
    {-0x4p-1024, -0x3.fffffcp+52, kInfinity},
    {0x2p+0, -0x3.ffe2p+12, 0x0p+0},
    {-0x2p+0, 0x1.fffffep+64, kInfinity},
    {0x1.028f5c28f5c29p+0, -0x8p-152, 0x1p+0},
    {-0x4p-1024, 0x1.fffffep+64, 0x0p+0},
    {-0x8p-4, 0x3.ffffffffffffep+52, 0x0p+0},
    {0xf.fffffp-4, 0x3p+0, 0xf.ffffd000003p-4},
    {-0x1.000002p+0, -0x1.234566p+76, 0x0p+0},
    {-0x8p-4, 0xf.ffffffffffff8p+1020, 0x0p+0},
    {0xf.ffffffffffff8p+1020, 0x4p-1076, 0x1p+0},
    {-0x8p-260, -0x5p+0, -kInfinity},
    {-0x8p-516, -0x4p+0, kInfinity},
    {-0x1p+0, -0x4.8d1598p+124, 0x1p+0},
    {-0xf.ffffffffffff8p+1020, 0x7.fffff8p+104, kInfinity},
    {-0x2.00008p+0, -0x3.ffep+12, 0x0p+0},
    {0x2p+0, -0x3.fffcp+12, 0x0p+0},
    {-0x8p-4, -0x1.fffffep+64, kInfinity},
    {0x7.fffb8p-4, 0x3.c9p+8, 0x7.ef09907c8d5f4p-972},
    {0x0p+0, 0x1p+64, 0x0p+0},
    {0xf.d70a3p-4, 0x8p-152, 0x1p+0},
    {-0x4p-128, 0x3.fffffcp+112, 0x0p+0},
    {-0x4p-128, -0x3.ffffffffffffep+52, kInfinity},
    {-0xf.ffffffffffff8p-4, -0x4.8d159e26af37cp+60, 0x1.5913bfacf4afp+840},
    {-0xf.fffffp+124, -0x3.fffffcp+52, 0x0p+0},
    {0xf.fffffp-4, 0x4.8d15ap+60, 0x0p+0},
    {0x9.8b82ap-4, -0x1.99907ap+12, kInfinity},
    {0xf.fffffp-4, -0x4.8d1598p+28, 0x2.13780c1d4b144p+104},
    {0x1p+0, 0x2.468accp+76, 0x1p+0},
    {-0xf.fffffp-4, 0x4.8d1598p+60, 0x0p+0},
    {0xf.fffffp-4, 0x1p+0, 0xf.fffffp-4},
    {-0x8p-972, 0x4p+52, 0x0p+0},
    {0xf.d70a3d70a3d78p-4, -0x4p-1076, 0x1p+0},
    {-0xf.ffffffffffff8p-4, -0x4.8d1598p+60, 0x1.590f9a6586a17p+840},
    {-0xf.ffffffffffff8p+1020, -0x1.fffffep+112, 0x0p+0},
    {-0x2p+0, -0x3.fffffcp+104, 0x0p+0},
    {-0xf.fffffp+124, -0x3.fffffcp+104, 0x0p+0},
    {0xf.fffffp-4, 0x1p+24, 0x5.e2d58a99d106p-4},
    {-0x8p-972, -0x3.fffffcp+52, kInfinity},
    {-0x4p-1024, 0x4p+104, 0x0p+0},
    {-0x4p-344, -0x4p+0, kInfinity},
    {-0xf.ffffffffffff8p+1020, -0x4p+104, 0x0p+0},
    {-0x4p-128, -0x4p+112, kInfinity},
    {-0x4p-128, 0x3.fffffcp+104, 0x0p+0},
    {0x1.0000000000001p+0, 0x1.23456789abcdfp+76, kInfinity},
    {-0x1p+0, -0x3.ffffffffffffep+112, 0x1p+0},
    {0x1p+0, -0x5p+0, 0x1p+0},
    {-0x1p+0, 0x4.8d1598p+124, 0x1p+0},
    {-0xf.ffffffffffff8p-4, -0x2.468acf13579bcp+76, kInfinity},
    {0x2.0cp+4, 0x0p+0, 0x1p+0},
    {-0x2.0000cp+0, -0x3.c9p+8, -0x7.f4ad0d74cb4d8p-972},
    {-0x1.0000000000001p+0, 0x2.468accp+60, 0x1.590f9a65867cap+840},
    {-0x2p+0, 0x3.fffffcp+104, kInfinity},
    {-0x8p-972, 0x1.fffffep+24, 0x0p+0},
    {0xf.fffffp+124, -0x4p-1076, 0x1p+0},
    {0xf.ffffffffffff8p-4, 0x2.468adp+76, 0x0p+0},
    {0x1.000002p+0, -0x2.468adp+60, 0x0p+0},
    {-0xf.fffffp+124, 0xf.ffffffffffff8p+60, kInfinity},
    {0x2p+0, -0x3.fe6p+8, 0x3.159ca845541b8p-1024},
    {-0x1p+0, -0x4p+104, 0x1p+0},
    {0x1p+0, -0x2.468accp+76, 0x1p+0},
    {0x1.0000000000001p+0, 0x2.468adp+60, 0x1.5914feaeb89dfp+840},
    {0x1p+72, 0x0p+0, 0x1p+0},
    {0xf.d70a4p-4, -0x4p-1076, 0x1p+0},
    {0x2.0cp+4, -0x0p+0, 0x1p+0},
    {-0x4p-128, 0x3p+0, -0x4p-380},
    {-0xf.fffffp+124, -0x1.fffffep+112, 0x0p+0},
    {-0x4p-1024, -0xf.ffffffffffff8p+60, kInfinity},
    {-0x0p+0, 0xb.19999p+0, 0x0p+0},
    {0xf.ffffffffffff8p-4, -0x2.468acf13579bep+76, kInfinity},
    {-0xf.fffffp+124, -0x2p+112, 0x0p+0},
    {-0x2p+64, 0x4p+0, 0x1p+260},
    {0x8p-4, 0x3.fecp+8, 0x2.60dfc14636e2cp-1024},
    {-0x8p-4, 0x2p+52, 0x0p+0},
    {0x1p+0, -0x2.468acf13579bep+76, 0x1p+0},
    {0x1p+0, 0x1p+72, 0x1p+0},
    {-0x8p-4, -0x2p+52, kInfinity},
    {0x7.fff98p-4, 0x3.c9p+8, 0x7.e78b24c88759p-972},
    {0x2p+0, -0x3.ffe8p+12, 0x0p+0},
    {0xf.fffffp-4, -0x4.8d159e26af378p+124, kInfinity},
    {-0x4p-1024, -0x3.fffffcp+104, kInfinity},
    {-0x7.fffbp-4, 0x3.ffep+12, 0x0p+0},
    {-0x4p-128, 0x2p+0, 0x1p-252},
    {0xf.fffffp-4, 0x4.8d1598p+124, 0x0p+0},
    {0x8p-4, 0x3.ffe2p+12, 0x0p+0},
    {0x1p+0, -0x4.8d159e26af37cp+60, 0x1p+0},
    {-0x0p+0, 0xf.fffffp+124, 0x0p+0},
    {0x1.000002p+0, -0x2.468acf13579bep+60, 0x0p+0},
    {0xap+0, -0xf.fffffp+124, 0x0p+0},
    {0x1p+0, 0x2.468acf13579bep+124, 0x1p+0},
    {-0x4p-128, 0x4p+112, 0x0p+0},
    {0x1.00000ep+0, 0x4p+28, kInfinity},
    {0xf.d70a3d70a3d7p-4, -0x8p-152, 0x1p+0},
    {-0x1p+0, 0xf.fffffp+60, 0x1p+0},
    {-0x0p+0, 0x7.fffff8p+104, 0x0p+0},
    {-0x4p-1024, -0xf.fffffp+60, kInfinity},
    {-0x1.000002p+0, 0x1.234568p+76, kInfinity},
    {0x0p+0, -0x0p+0, 0x1p+0},
    {-0x1p+0, -0x1.234566p+76, 0x1p+0},
    {0x2p+0, -0x3.ffecp+12, 0x0p+0},
    {-0xf.fffffp+124, -0x1p+64, 0x0p+0},
    {-0x1p+0, -0x4.8d159e26af37cp+124, 0x1p+0},
    {-0x2p+0, -0x3.ffffffffffffep+112, 0x0p+0},
    {0x1p+0, 0x2.468acf13579bep+60, 0x1p+0},
    {0x1p+0, -0x4.8d15ap+60, 0x1p+0},
    {-0x2p+0, -0x1.fffffep+64, 0x0p+0},
    {0xf.ffffffffffff8p-4, -0x2.468acf13579bcp+76, kInfinity},
    {0x1.000002p+0, -0x1.234566p+76, 0x0p+0},
    {-0x8p-972, -0x2p+52, kInfinity},
    {-0xf.ffffffffffff8p+1020, 0x4p+52, kInfinity},
    {-0x1p+0, -0x4.8d15ap+60, 0x1p+0},
    {0xf.fffffp-4, 0x4.8d159e26af378p+124, 0x0p+0},
    {0x2p+0, -0x3.fe8p+8, 0x2.d413cccfe7798p-1024},
    {-0x0p+0, 0x8p-4, 0x0p+0},
    {-0x8p-4, 0xf.ffffffffffff8p+60, 0x0p+0},
    {-0x1.00000ep+0, 0x4p+28, kInfinity},
    {0.6840442338072671, 2.4, 0.4019777798321958},
    {0x1p+0, -0x7p+0, 0x1p+0},
    {0x1p+0, -0x1.23456789abcdfp+76, 0x1p+0},
    {0x2.0000ep+0, -0x3.ffep+12, 0x0p+0},
    {-0x4p-1024, -0x7.ffffffffffffcp+104, kInfinity},
    {0x8p-4, 0x3.fff4p+12, 0x0p+0},
    {-0xf.ffffffffffff8p-4, 0x4.8d15ap+60, 0xb.dea0deefbcfdp-844},
    {-0xf.ffffffffffff8p+1020, -0x3.ffffffffffffep+52, 0x0p+0},
    {0x1p+0, -0x1.23456789abcdep+76, 0x1p+0},
    {-0x8p-4, -0x4p+104, kInfinity},
    {-0x1p+0, 0x4.8d15ap+60, 0x1p+0},
    {-0x8p-4, 0x1.fffffffffffffp+112, 0x0p+0},
    {-0x8p-972, -0x4p+104, kInfinity},
    {-0x1.000002p+0, -0x2.468acf13579bep+124, 0x0p+0},
    {0x8p-4, 0x3.feap+8, 0x2.97fb5aa6c545p-1024},
    {-0xf.fffffp+124, 0x1.fffffep+24, kInfinity},
    {-0x4p-1024, 0xf.fffffp+60, 0x0p+0},
    {-0x2p-44, -0x5p+0, -0x8p+212},
    {-0x4p-128, 0x3.fffffcp+52, 0x0p+0},
    {-0x4p-128, -0x8p+104, kInfinity},
    {-0x1.000002p+0, -0x2.468accp+60, 0x0p+0},
    {0x2.0000ap+0, -0x3.fffp+12, 0x0p+0},
    {0x7.fffb8p-4, 0x3.fep+8, 0x3.f70e8bd90a69cp-1024},
    {-0x2p+0, 0x1p+64, kInfinity},
    {-0x1p+0, 0x4.8d159e26af37cp+60, 0x1p+0},
    {-0x0p+0, 0xb.1999999999998p+0, 0x0p+0},
    {-0xf.ffffffffffff8p+1020, 0x4p+112, kInfinity},
    {-0x4p-1024, 0x3.fffffcp+52, 0x0p+0},
    {0x7.fff88p-4, 0x3.fffp+12, 0x0p+0},
    {-0x4p-128, -0x1.fffffep+64, kInfinity},
    {-0x8p-972, 0x2p+112, 0x0p+0},
    {0x2p+0, -0x3.fff4p+12, 0x0p+0},
    {0x8p-4, 0x7.e8p+4, 0x2.d413cccfe779ap-128},
    {-0xf.ffffffffffff8p+1020, 0x3.fffffcp+52, kInfinity},
    {-0xf.fffffp+124, -0x4p+104, 0x0p+0},
    {-0x1p+0, 0x2.468acf13579bep+76, 0x1p+0},
    {0x8p-4, 0x3.ffe8p+12, 0x0p+0},
    {-0x4p-128, -0x1.fffffffffffffp+64, kInfinity},
    {0x1.000002p+0, -0x2.468accp+60, 0x0p+0},
    {0x1p+0, -0x3p+0, 0x1p+0},
    {-0x1.000002p+0, 0x2.468accp+60, kInfinity},
    {0x8p-152, 0x8p-152, 0x1p+0},
    {0x2p+0, -0x7.e6p+4, 0x3.159ca845541b6p-128},
    {-0xf.fffffp+124, -0x3.ffffffffffffep+104, 0x0p+0},
    {-0xf.ffffffffffff8p+1020, 0x1.fffffep+24, kInfinity},
    {-0x8p-972, 0x3.fffffcp+112, 0x0p+0},
    {-0x4p-1024, -0xf.fffffp+20, -kInfinity},
    {-0x2p+0, -0xf.ffffffffffff8p+60, 0x0p+0},
    {-0x2p+0, -0x1.fffffffffffffp+112, 0x0p+0},
    {-0x2p+0, -0x2p+52, 0x0p+0},
    {-0x4p-1024, 0x3.fffffcp+112, 0x0p+0},
    {0x1.0000000000001p+0, -0x3p+0, 0xf.fffffffffffdp-4},
    {-0x4p-128, 0x2p+112, 0x0p+0},
    {0x8p-4, 0x3.feep+8, 0x2.2e57078faa2f4p-1024},
    {-0xf.ffffffffffff8p+1020, -0x3p+0, -0x0p+0},
    {0x1.000002p+0, -0x2.468accp+28, 0x7.b4fd685e23a2cp-108},
    {-0x8p-4, -0x1.fffffffffffffp+112, kInfinity},
    {-0x1.000002p+0, -0x2.468acf13579bcp+124, 0x0p+0},
    {0x1p+0, -0x4.8d15ap+124, 0x1p+0},
    {0x1p+0, -0x4.8d1598p+60, 0x1p+0},
    {-0x2p-44, -0x4p+0, 0x1p+172},
    {-0x4p-1024, 0xf.ffffffffffff8p+60, 0x0p+0},
    {-0x1.000002p+0, 0x2.468acf13579bep+124, kInfinity},
    {0x3.3b2e3cp+88, -0xb.6p+4, 0x0p+0},
    {-0x2p+0, -0x4p+52, 0x0p+0},
    {-0x1.000002p+0, 0x2.468accp+28, 0x2.1377295ae8b6ap+104},
    {-0x4p+340, 0x5p+0, -kInfinity},
    {0x2.000b3p+0, -0x3.fep+8, 0x3.aa76a38cf5d88p-1024},
    {-0x0p+0, 0x8p+124, 0x0p+0},
    {-0x4p+24, 0x5p+0, -0x4p+128},
    {0xf.ffffffffffff8p-4, 0x4.8d159e26af37cp+60, 0xb.deabd7ffdaef8p-844},
    {-0xf.fffffp-4, 0x4.8d1598p+28, 0x7.b4fa1e8fc265p-108},
    {0x1.0000000000001p+0, -0x2.468adp+60, 0xb.dea0deefbe41p-844},
    {-0x4p-128, -0x1p+64, kInfinity},
};

struct {
  double input;
  double expected;
} kLogTestData[] = {
    {0xe.a0289p-4, -0x1.6fe0d0a6311e3p-4},
    {0xf.ffffffffffff8p+1020, 0x2.c5c85fdf473dep+8},
    {0x2p+0, 0xb.17217f7d1cf78p-4},
    {0xe.a0288p-4, -0x1.6fe0e22718ad7p-4},
    {0x2.b7e15p+0, 0xf.fffff7d922f5p-4},
    {0x2.b7e154p+0, 0x1.000000f647926p+0},
    {0x8p-972, -0x2.9fa8dcb9092a6p+8},
    {0x2.b7e151628aed4p+0, 0x1p+0},
    {0x1.6c3f6p+0, 0x5.a47aee2b5c35p-4},
    {0x4p-1024, -0x2.c4657baf579a4p+8},
    {0x1p+0, 0x0p+0},
    {0x4p-128, -0x5.75627cbf9441cp+4},
    {0xcp-4, -0x4.9a58844d36e48p-4},
    {0x2.b7e151628aed2p+0, 0x1p+0},
    {0x1.000002p+0, 0x1.fffffe000002bp-24},
    {0x5.e2d59p-4, -0xf.fffff952d5f5p-4},
    {0x5.e2d58d8b3bcep-4, -0x1p+0},
    {0xb.0d5dfp-4, -0x5.eb58f885a32d8p-4},
    {0xa.ae688p-4, -0x6.772d36f0dd28cp-4},
    {0x2.1b17c2887e938p+928, 0x2.83fc3c37fc59p+8},
    {0xf.fffffp-4, -0x1.0000008000005p-24},
    {0x1.770072p+0, 0x6.1ba943bb20434p-4},
    {0x5.e2d588p-4, -0x1.000000f11e086p+0},
    {0x1.017f8ap+44, 0x1.e811a8a66aa57p+4},
    {0x1.0b5c1ep+36, 0x1.8ff28cfed79a1p+4},
    {0x1.929d9cp+0, 0x7.3eb06c60714c4p-4},
    {0x1.0000000000001p+0, 0xf.ffffffffffff8p-56},
    {0x8p-152, -0x6.74767f33d1dcp+4},
    {0xf.fffffp+124, 0x5.8b90bfae8e7bcp+4},
    {0x4p-1076, -0x2.e870a88dae386p+8},
    {0xap+0, 0x2.4d763776aaa2cp+0},
    {0xf.ffffffffffff8p-4, -0x8p-56},
    {0x5.e2d58d8b3bcdcp-4, -0x1.0000000000001p+0},
};

}  // namespace

TEST(Ieee754, FdlibmPow) {
  for (size_t i = 0; i < arraysize(kPowTestData); ++i) {
    CHECK_LE(
        ulp_distance(fdlibm_pow(kPowTestData[i].input1, kPowTestData[i].input2),
                     kPowTestData[i].expected),
        1);
  }
}

TEST(Ieee754, LibmPow) {
  for (size_t i = 0; i < arraysize(kPowTestData); ++i) {
    CHECK_LE(
        ulp_distance(libm_pow(kPowTestData[i].input1, kPowTestData[i].input2),
                     kPowTestData[i].expected),
        1);
  }
}

TEST(Ieee754, FdlibmLog) {
  EXPECT_THAT(fdlibm_log(kQNaN), IsNaN());
  EXPECT_THAT(fdlibm_log(kSNaN), IsNaN());
  EXPECT_THAT(fdlibm_log(-kInfinity), IsNaN());
  EXPECT_THAT(fdlibm_log(-1.0), IsNaN());
  EXPECT_EQ(-kInfinity, fdlibm_log(-0.0));
  EXPECT_EQ(-kInfinity, fdlibm_log(0.0));
  EXPECT_EQ(0.0, fdlibm_log(1.0));
  EXPECT_EQ(kInfinity, fdlibm_log(kInfinity));

  // Test that log(E) produces the correctly rounded result.
  EXPECT_EQ(1.0, fdlibm_log(kE));

  for (size_t i = 0; i < arraysize(kLogTestData); ++i) {
    CHECK_LE(ulp_distance(fdlibm_log(kLogTestData[i].input),
                          kLogTestData[i].expected),
             1);
  }
}

TEST(Ieee754, LibmLog) {
  EXPECT_THAT(libm_log(kQNaN), IsNaN());
  EXPECT_THAT(libm_log(kSNaN), IsNaN());
  EXPECT_THAT(libm_log(-kInfinity), IsNaN());
  EXPECT_THAT(libm_log(-1.0), IsNaN());
  EXPECT_EQ(-kInfinity, libm_log(-0.0));
  EXPECT_EQ(-kInfinity, libm_log(0.0));
  EXPECT_EQ(0.0, libm_log(1.0));
  EXPECT_EQ(kInfinity, libm_log(kInfinity));

  // Test that log(E) produces the correctly rounded result.
  EXPECT_EQ(1.0, libm_log(kE));

  for (size_t i = 0; i < arraysize(kLogTestData); ++i) {
    CHECK_LE(
        ulp_distance(libm_log(kLogTestData[i].input), kLogTestData[i].expected),
        1);
  }
}
#else
TEST(Ieee754, Log) {
  EXPECT_THAT(log(kQNaN), IsNaN());
  EXPECT_THAT(log(kSNaN), IsNaN());
  EXPECT_THAT(log(-kInfinity), IsNaN());
  EXPECT_THAT(log(-1.0), IsNaN());
  EXPECT_EQ(-kInfinity, log(-0.0));
  EXPECT_EQ(-kInfinity, log(0.0));
  EXPECT_EQ(0.0, log(1.0));
  EXPECT_EQ(kInfinity, log(kInfinity));

  // Test that log(E) produces the correctly rounded result.
  EXPECT_EQ(1.0, log(kE));
}
#endif

TEST(Ieee754, Log1p) {
  EXPECT_THAT(log1p(kQNaN), IsNaN());
  EXPECT_THAT(log1p(kSNaN), IsNaN());
  EXPECT_THAT(log1p(-kInfinity), IsNaN());
  EXPECT_EQ(-kInfinity, log1p(-1.0));
  EXPECT_EQ(0.0, log1p(0.0));
  EXPECT_EQ(-0.0, log1p(-0.0));
  EXPECT_EQ(kInfinity, log1p(kInfinity));
  EXPECT_EQ(6.9756137364252422e-03, log1p(0.007));
  EXPECT_EQ(709.782712893384, log1p(1.7976931348623157e308));
  EXPECT_EQ(2.7755575615628914e-17, log1p(2.7755575615628914e-17));
  EXPECT_EQ(9.313225741817976e-10, log1p(9.313225746154785e-10));
  EXPECT_EQ(-0.2876820724517809, log1p(-0.25));
  EXPECT_EQ(0.22314355131420976, log1p(0.25));
  EXPECT_EQ(2.3978952727983707, log1p(10));
  EXPECT_EQ(36.841361487904734, log1p(10e15));
  EXPECT_EQ(37.08337388996168, log1p(12738099905822720));
  EXPECT_EQ(37.08336444902049, log1p(12737979646738432));
  EXPECT_EQ(1.3862943611198906, log1p(3));
  EXPECT_EQ(1.3862945995384413, log1p(3 + 9.5367431640625e-7));
  EXPECT_EQ(0.5596157879354227, log1p(0.75));
  EXPECT_EQ(0.8109302162163288, log1p(1.25));
}

TEST(Ieee754, Log2) {
  EXPECT_THAT(log2(kQNaN), IsNaN());
  EXPECT_THAT(log2(kSNaN), IsNaN());
  EXPECT_THAT(log2(-kInfinity), IsNaN());
  EXPECT_THAT(log2(-1.0), IsNaN());
  EXPECT_EQ(-kInfinity, log2(0.0));
  EXPECT_EQ(-kInfinity, log2(-0.0));
  EXPECT_EQ(kInfinity, log2(kInfinity));
}

TEST(Ieee754, Log10) {
  EXPECT_THAT(log10(kQNaN), IsNaN());
  EXPECT_THAT(log10(kSNaN), IsNaN());
  EXPECT_THAT(log10(-kInfinity), IsNaN());
  EXPECT_THAT(log10(-1.0), IsNaN());
  EXPECT_EQ(-kInfinity, log10(0.0));
  EXPECT_EQ(-kInfinity, log10(-0.0));
  EXPECT_EQ(kInfinity, log10(kInfinity));
  EXPECT_EQ(3.0, log10(1000.0));
  EXPECT_EQ(14.0, log10(100000000000000));  // log10(10 ^ 14)
  EXPECT_EQ(3.7389561269540406, log10(5482.2158));
  EXPECT_EQ(14.661551142893833, log10(458723662312872.125782332587));
  EXPECT_EQ(-0.9083828622192334, log10(0.12348583358871));
  EXPECT_EQ(5.0, log10(100000.0));
}

TEST(Ieee754, Cbrt) {
  EXPECT_THAT(cbrt(kQNaN), IsNaN());
  EXPECT_THAT(cbrt(kSNaN), IsNaN());
  EXPECT_EQ(kInfinity, cbrt(kInfinity));
  EXPECT_EQ(-kInfinity, cbrt(-kInfinity));
  EXPECT_EQ(1.4422495703074083, cbrt(3));
  EXPECT_EQ(100, cbrt(100 * 100 * 100));
  EXPECT_EQ(46.415888336127786, cbrt(100000));
}

TEST(Ieee754, Sinh) {
  // Test values mentioned in the EcmaScript spec.
  EXPECT_THAT(sinh(kQNaN), IsNaN());
  EXPECT_THAT(sinh(kSNaN), IsNaN());
  EXPECT_THAT(sinh(kInfinity), kInfinity);
  EXPECT_THAT(sinh(-kInfinity), -kInfinity);
  EXPECT_EQ(0.0, sinh(0.0));
  EXPECT_EQ(-0.0, sinh(-0.0));
}

TEST(Ieee754, Tan) {
  // Test values mentioned in the EcmaScript spec.
  EXPECT_THAT(tan(kQNaN), IsNaN());
  EXPECT_THAT(tan(kSNaN), IsNaN());
  EXPECT_THAT(tan(kInfinity), IsNaN());
  EXPECT_THAT(tan(-kInfinity), IsNaN());

  // Tests for tan for |x| < pi/4
  EXPECT_EQ(kInfinity, Divide(1.0, tan(0.0)));
  EXPECT_EQ(-kInfinity, Divide(1.0, tan(-0.0)));
  // tan(x) = x for |x| < 2^-28
  EXPECT_EQ(2.3283064365386963e-10, tan(2.3283064365386963e-10));
  EXPECT_EQ(-2.3283064365386963e-10, tan(-2.3283064365386963e-10));
  // Test KERNELTAN for |x| > 0.67434.
  EXPECT_EQ(0.8211418015898941, tan(11.0 / 16.0));
  EXPECT_EQ(-0.8211418015898941, tan(-11.0 / 16.0));
  EXPECT_EQ(0.41421356237309503, tan(0.39269908169872414));
  // crbug/427468
  EXPECT_EQ(0.7993357819992383, tan(0.6743358));

  // Tests for tan.
  EXPECT_EQ(3.725290298461914e-9, tan(3.725290298461914e-9));
  // Test that tan(PI/2) != Infinity since PI is not exact.
  EXPECT_EQ(1.633123935319537e16, tan(kPI / 2));
  // Cover different code paths in KERNELTAN (tangent and cotangent)
  EXPECT_EQ(0.5463024898437905, tan(0.5));
  EXPECT_EQ(2.0000000000000027, tan(1.107148717794091));
  EXPECT_EQ(-1.0000000000000004, tan(7.0 / 4.0 * kPI));
  EXPECT_EQ(0.9999999999999994, tan(9.0 / 4.0 * kPI));
  EXPECT_EQ(-6.420676210313675e-11, tan(1048576.0 / 2.0 * kPI));
  EXPECT_EQ(2.910566692924059e11, tan(1048575.0 / 2.0 * kPI));

  // Test Hayne-Panek reduction.
  EXPECT_EQ(-0.40806638884180424e0, tan(kTwo120));
  EXPECT_EQ(0.40806638884180424e0, tan(-kTwo120));
}

TEST(Ieee754, Tanh) {
  // Test values mentioned in the EcmaScript spec.
  EXPECT_THAT(tanh(kQNaN), IsNaN());
  EXPECT_THAT(tanh(kSNaN), IsNaN());
  EXPECT_THAT(tanh(kInfinity), 1);
  EXPECT_THAT(tanh(-kInfinity), -1);
  EXPECT_EQ(0.0, tanh(0.0));
  EXPECT_EQ(-0.0, tanh(-0.0));
}

}  // namespace ieee754
}  // namespace base
}  // namespace v8
