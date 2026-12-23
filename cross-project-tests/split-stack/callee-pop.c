// i386 functions that pop their arguments also pop them if they return through
// the "ret" that follows the call of __morestack.

// FIXME: The "ret" after the call of __morestack pops nothing.
// XFAIL: *

// REQUIRES: split-stack-x86
// RUN: %clang_x86 -O0 %s -o %t && %t
// RUN: %clang_x86 -O2 %s -o %t && %t

#include "Inputs/split-stack.h"

typedef struct {
  long A[5];
} Struct;

static volatile int Zero;

#define FRAME                                                                  \
  char Buf[1000];                                                              \
  escape(Buf);                                                                 \
  CHECK_STACK()

// Pops the address of the result.
NOINLINE Struct structReturn(int A, int B) {
  FRAME;
  Struct Result = {{A, B, 3, 4, 5}};
  return Result;
}

NOINLINE __attribute__((stdcall)) int stdcallSum(int A, int B, int C) {
  FRAME;
  return A * 100 + B * 10 + C;
}

NOINLINE __attribute__((fastcall)) int fastcallSum(int A, int B, int C, int D) {
  FRAME;
  return A * 1000 + B * 100 + C * 10 + D;
}

NOINLINE __attribute__((thiscall)) int thiscallSum(int A, int B, int C) {
  FRAME;
  return A * 100 + B * 10 + C;
}

NOSPLIT static char *getSP(void) { return (char *)__builtin_frame_address(0); }

NOSPLIT static void callAll(void) {
  int Z = Zero;
  char *SP = getSP();

  Struct S = structReturn(Z + 1, Z + 2);
  CHECK(S.A[0] == 1 && S.A[1] == 2 && S.A[2] == 3 && S.A[4] == 5);
  CHECK(getSP() == SP);

  CHECK(stdcallSum(Z + 1, Z + 2, Z + 3) == 123);
  CHECK(getSP() == SP);

  CHECK(fastcallSum(Z + 1, Z + 2, Z + 3, Z + 4) == 1234);
  CHECK(getSP() == SP);

  CHECK(thiscallSum(Z + 1, Z + 2, Z + 3) == 123);
  CHECK(getSP() == SP);
}

int main(void) {
  sweep(callAll, 2048);
  return report();
}
