// The entry check goes before the probes of -fstack-clash-protection, also if
// they form a loop that realigns the stack.

// FIXME: The entry check jumps over the first probes.
// XFAIL: *

// RUN: %clang_x64 -fstack-clash-protection -O0 %s -o %t && %t
// RUN: %clang_x64 -fstack-clash-protection -O2 %s -o %t && %t
// RUN: %if split-stack-x86 %{ %clang_x86 -fstack-clash-protection -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -fstack-clash-protection -O2 %s -o %t && %t %}

#include "Inputs/split-stack.h"

static volatile int Zero;

#define DEFINE_FUNCTION(Name, Size, Alignment)                                 \
  NOINLINE int Name(int A, int B, int C, int D, int E, int F) {                \
    __attribute__((aligned(Alignment))) char Buf[Size];                        \
    escape(Buf);                                                               \
    CHECK(isAligned(Buf, Alignment));                                          \
    CHECK(A == 1 && B == 2 && C == 3 && D == 4 && E == 5 && F == 6);           \
    CHECK_STACK();                                                             \
    return A + F;                                                              \
  }

DEFINE_FUNCTION(small, 300, 16)
DEFINE_FUNCTION(large, 20000, 16)
DEFINE_FUNCTION(realigned, 20000, 8192)

NOSPLIT static void callSmall(void) {
  int Z = Zero;
  CHECK(small(Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6) == 7);
}

NOSPLIT static void callLarge(void) {
  int Z = Zero;
  CHECK(large(Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6) == 7);
}

NOSPLIT static void callRealigned(void) {
  int Z = Zero;
  CHECK(realigned(Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6) == 7);
}

int main(void) {
  sweep(callSmall, 1024);
  sweep(callLarge, 32768);
  sweep(callRealigned, 65536);
  return report();
}
