// With interprocedural register allocation, callers keep values in registers
// that a function does not use. But __morestack can change these registers.

// RUN: %if split-stack-x64 %{ %clang_x64 -O2 -mllvm -enable-ipra %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O2 -mllvm -enable-ipra %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O2 -mllvm -enable-ipra %s -o %t && %t %}

#include "Inputs/split-stack.h"

static volatile int One = 1;
static volatile double Two = 2;

NOINLINE static int increment(int X) {
  char Buf[300];
  escape(Buf);
  return X + 1;
}

NOSPLIT static void callIncrement(void) {
  int A = One;
  CHECK(increment(A) + A == 3);
}

// Uses nearly all registers that the function does not use.
NOSPLIT static void callIncrementManyValues(void) {
  int A = One, B = One, C = One, D = One, E = One, F = One;
  int G = One, H = One, I = One, J = One, K = One, L = One;
  double M = Two, N = Two, O = Two, P = Two;
  CHECK(increment(A) == 2);
  CHECK(A == 1 && B == 1 && C == 1 && D == 1 && E == 1 && F == 1);
  CHECK(G == 1 && H == 1 && I == 1 && J == 1 && K == 1 && L == 1);
  CHECK(M == 2 && N == 2 && O == 2 && P == 2);
}

int main(void) {
  sweep(callIncrement, 1024);
  sweep(callIncrementManyValues, 1024);
  return report();
}
