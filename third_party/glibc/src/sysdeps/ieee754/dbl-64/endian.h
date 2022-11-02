#include "include/v8config.h"

// NOTE: this file had no copyright notice, and has been changed based to use
// v8 defines for endian type.

#if defined V8_TARGET_BIG_ENDIAN
#  define BIG_ENDI 1
#  undef LITTLE_ENDI
#  define HIGH_HALF 0
#  define  LOW_HALF 1
# else
#   undef BIG_ENDI
#   define LITTLE_ENDI 1
#   define HIGH_HALF 1
#   define  LOW_HALF 0
#endif
