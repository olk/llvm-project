// Arguments and return values survive the change to another stack segment.

// RUN: %if split-stack-x64 %{ %clang_x64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -O2 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O2 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O2 %s -o %t && %t %}

#include "Inputs/split-stack.h"

typedef struct {
  long A, B;
} Pair;

typedef struct {
  double A, B;
} DoublePair;

typedef struct {
  char C[200];
} Block;

// The compiler does not know the value, so it cannot fold the arguments.
static volatile int Zero;

// The frame decides whether the check needs a scratch register.
#define SMALL_FRAME                                                            \
  char Buf[64];                                                                \
  escape(Buf)
#define LARGE_FRAME                                                            \
  char Buf[1000];                                                              \
  escape(Buf);                                                                 \
  CHECK_STACK()

// More arguments than there are argument registers.
#define DEFINE_TAKE(Name, FRAME)                                               \
  NOINLINE void Name(int A, long long B, double C, int D, float E, long F,     \
                     double G, short H, int I, long long J, double K,          \
                     double L, double M, double N, double O, double P,         \
                     Block Q, int R) {                                         \
    FRAME;                                                                     \
    CHECK(A == 1 && B == 2 && C == 3 && D == 4 && E == 5 && F == 6 && G == 7); \
    CHECK(H == 8 && I == 9 && J == 10 && K == 11 && L == 12 && M == 13);       \
    CHECK(N == 14 && O == 15 && P == 16 && Q.C[0] == 17 && Q.C[199] == 18);    \
    CHECK(R == 19);                                                            \
  }

DEFINE_TAKE(takeSmall, SMALL_FRAME)
DEFINE_TAKE(takeLarge, LARGE_FRAME)

#define DEFINE_RETURNS(Suffix, FRAME)                                          \
  NOINLINE long double longDouble##Suffix(int X) {                             \
    FRAME;                                                                     \
    return X + 5;                                                              \
  }                                                                            \
  NOINLINE long long longLong##Suffix(int X) {                                 \
    FRAME;                                                                     \
    return X + (6LL << 32);                                                    \
  }

DEFINE_RETURNS(Small, SMALL_FRAME)
DEFINE_RETURNS(Large, LARGE_FRAME)

// callee-pop.c covers i386, which returns these structs in memory.
#ifndef __i386__
NOINLINE Pair pair(int X) {
  LARGE_FRAME;
  Pair Result = {X + 1, X + 2};
  return Result;
}

NOINLINE DoublePair doublePair(int X) {
  LARGE_FRAME;
  DoublePair Result = {X + 3, X + 4};
  return Result;
}

NOSPLIT static void callPairs(void) {
  Pair Ints = pair(Zero);
  CHECK(Ints.A == 1 && Ints.B == 2);
  DoublePair Doubles = doublePair(Zero);
  CHECK(Doubles.A == 3 && Doubles.B == 4);
}
#endif

// AArch64 returns this structure in four vector registers.
#ifdef __aarch64__
NOINLINE StackArg quad(int X) {
  LARGE_FRAME;
  StackArg Result = {{X + 1, X + 2, X + 3, X + 4}};
  return Result;
}

NOSPLIT static void callQuad(void) {
  StackArg Quad = quad(Zero);
  CHECK(Quad.A[0] == 1 && Quad.A[1] == 2 && Quad.A[2] == 3 && Quad.A[3] == 4);
}
#endif

NOINLINE static void callTake(void) {
  int Z = Zero;
  Block Q = {{17}};
  Q.C[199] = 18;
  takeSmall(Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6, Z + 7, Z + 8, Z + 9,
            Z + 10, Z + 11, Z + 12, Z + 13, Z + 14, Z + 15, Z + 16, Q, Z + 19);
  takeLarge(Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6, Z + 7, Z + 8, Z + 9,
            Z + 10, Z + 11, Z + 12, Z + 13, Z + 14, Z + 15, Z + 16, Q, Z + 19);
}

NOSPLIT static void callScalars(void) {
  CHECK(longDoubleSmall(Zero) == 5);
  CHECK(longDoubleLarge(Zero) == 5);
  CHECK(longLongSmall(Zero) == 6LL << 32);
  CHECK(longLongLarge(Zero) == 6LL << 32);
}

int main(void) {
  sweep(callTake, 4096);
  sweep(callScalars, 2048);
#ifndef __i386__
  sweep(callPairs, 2048);
#endif
#ifdef __aarch64__
  sweep(callQuad, 2048);
#endif
  return report();
}
