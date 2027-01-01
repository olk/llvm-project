// A function with its own ZA state keeps a buffer on its stack, in which other
// functions save this state. The size of the buffer depends on the vector length.

// REQUIRES: split-stack-aarch64-sme
// RUN: %clang_aarch64 -march=armv9-a+sme -O0 %s -o %t && %t
// RUN: %clang_aarch64 -march=armv9-a+sme -O2 %s -o %t && %t

#include "Inputs/split-stack.h"
#include <arm_sme.h>

static volatile int Size;

__arm_new("za") NOINLINE static void overwriteZA(void) {
  char Buf[2000];
  escape(Buf);
  svzero_za();
}

// Functions that share ZA with their caller cannot check the stack.
#define INLINE __attribute__((always_inline)) static inline

INLINE void setZA(void) __arm_out("za") {
  unsigned char Row[256];
  for (unsigned I = 0; I != svcntsb(); ++I) {
    for (unsigned J = 0; J != sizeof(Row); ++J)
      Row[J] = (unsigned char)(I * 3 + J);
    svldr_za(I, Row);
  }
}

INLINE int isZASet(void) __arm_in("za") {
  unsigned char Row[256];
  for (unsigned I = 0; I != svcntsb(); ++I) {
    svstr_za(I, Row);
    for (unsigned J = 0; J != svcntsb(); ++J)
      if (Row[J] != (unsigned char)(I * 3 + J))
        return 0;
  }
  return 1;
}

__arm_new("za") NOINLINE static void fixedFrame(void) {
  char Buf[300];
  escape(Buf);
  setZA();
  CHECK_STACK();
  overwriteZA();
  CHECK(isZASet());
}

// If the stack is too small for the array, libgcc allocates it on the heap. ZA
// is in use during this call.
__arm_new("za") NOINLINE static void dynamicFrame(void) {
  char Buf[300];
  escape(Buf);
  setZA();
  int N = Size;
  char Dynamic[N];
  escape(Dynamic);
  Dynamic[0] = 1;
  Dynamic[N - 1] = 2;
  CHECK_STACK();
  overwriteZA();
  CHECK(Dynamic[0] == 1 && Dynamic[N - 1] == 2);
  CHECK(isZASet());
}

NOINLINE static void callFixed(void) { fixedFrame(); }
NOINLINE static void callDynamic(void) { dynamicFrame(); }

int main(void) {
  long MaxRoom = (long)(svcntsb() * svcntsb()) + 4096;
  sweep(callFixed, MaxRoom);
  Size = 100;
  sweep(callDynamic, MaxRoom);
  Size = 50000;
  sweep(callDynamic, MaxRoom);
  return report();
}
