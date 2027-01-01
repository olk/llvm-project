// Variadic functions read their arguments from the segment of the caller.

// RUN: %if split-stack-x64 %{ %clang_x64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -O2 %s -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -O2 -fcf-protection=branch %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O2 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O2 -fcf-protection=branch %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O2 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O2 -mbranch-protection=standard %s -o %t && %t %}

#include "Inputs/split-stack.h"
#include <stdarg.h>

typedef struct {
  int I[25];
} Block;

typedef struct {
  long A[5];
} Struct;

static volatile int Zero;

#define SMALL_FRAME
#define LARGE_FRAME                                                            \
  char Buf[1000];                                                              \
  escape(Buf);                                                                 \
  CHECK_STACK()

// Uses the arguments of another function, on another segment.
NOINLINE void checkIntList(int First, int Count, va_list Args) {
  LARGE_FRAME;
  for (int I = 0; I != Count; ++I)
    CHECK(va_arg(Args, int) == First + I);
}

#define DEFINE_FUNCTIONS(Suffix, FRAME)                                        \
  NOINLINE int first##Suffix(int Fixed, ...) {                                 \
    FRAME;                                                                     \
    va_list Args;                                                              \
    va_start(Args, Fixed);                                                     \
    int Result = va_arg(Args, int);                                            \
    va_end(Args);                                                              \
    return Fixed * 10 + Result;                                                \
  }                                                                            \
                                                                               \
  NOINLINE void ints##Suffix(int Count, ...) {                                 \
    FRAME;                                                                     \
    va_list Args, Copy;                                                        \
    va_start(Args, Count);                                                     \
    CHECK(va_arg(Args, int) == 1);                                             \
    va_copy(Copy, Args);                                                       \
    for (int I = 1; I != Count; ++I)                                           \
      CHECK(va_arg(Args, int) == I + 1);                                       \
    va_end(Args);                                                              \
    checkIntList(2, Count - 1, Copy);                                          \
    va_end(Copy);                                                              \
  }                                                                            \
                                                                               \
  NOINLINE void doubles##Suffix(int Count, ...) {                              \
    FRAME;                                                                     \
    va_list Args;                                                              \
    va_start(Args, Count);                                                     \
    for (int I = 0; I != Count; ++I)                                           \
      CHECK(va_arg(Args, double) == I + 0.5);                                  \
    va_end(Args);                                                              \
  }                                                                            \
                                                                               \
  /* Has fixed arguments on the stack, and pops one on i386. */                \
  NOINLINE Struct mixed##Suffix(int A, double B, Block C, long long D, int E,  \
                                int F, int G, int H, int I, int J, ...) {      \
    FRAME;                                                                     \
    CHECK(A == 1 && B == 2 && C.I[0] == 3 && C.I[24] == 4 && D == 5);          \
    CHECK(E == 6 && F == 7 && G == 8 && H == 9 && I == 10 && J == 11);         \
    va_list Args;                                                              \
    va_start(Args, J);                                                         \
    CHECK(va_arg(Args, int) == 12);                                            \
    CHECK(va_arg(Args, long double) == 13);                                    \
    Block Variadic = va_arg(Args, Block);                                      \
    CHECK(Variadic.I[0] == 3 && Variadic.I[24] == 4);                          \
    CHECK(va_arg(Args, long long) == 14);                                      \
    CHECK(va_arg(Args, double) == 15);                                         \
    va_end(Args);                                                              \
    Struct Result = {{A, 0, 0, 0, E}};                                         \
    return Result;                                                             \
  }

DEFINE_FUNCTIONS(Small, SMALL_FRAME)
DEFINE_FUNCTIONS(Large, LARGE_FRAME)

// Has a realigned frame, and calls itself while it still reads its arguments.
// On x86, the compiler accesses the frame through RBX or ESI, and has to cope
// with the inline assembly that overwrites it.
NOINLINE void nested(int Depth, ...) {
  __attribute__((aligned(256))) char Aligned[256];
  escape(Aligned);
  CHECK(isAligned(Aligned, 256));
  char Dynamic[Depth + 1];
  escape(Dynamic);
#if defined(__aarch64__)
  __asm__ volatile("mov x20, xzr" : : : "x20");
#elif defined(__x86_64__)
  __asm__ volatile("xorl %%ebx, %%ebx" : : : "rbx");
#else
  __asm__ volatile("xorl %%esi, %%esi" : : : "esi");
#endif
  va_list Args;
  va_start(Args, Depth);
  for (int I = 1; I != 9; ++I)
    CHECK(va_arg(Args, int) == Depth + I);
  if (Depth != 0)
    nested(Depth - 1, Depth, Depth + 1, Depth + 2, Depth + 3, Depth + 4,
           Depth + 5, Depth + 6, Depth + 7);
  // Reads the arguments again after the segments of the calls are gone.
  CHECK(va_arg(Args, int) == Depth + 9 || Depth != 40);
  va_end(Args);
  CHECK_STACK();
}

// Does not read its variadic arguments.
NOINLINE void unused(int Fixed, ...) {
  LARGE_FRAME;
  CHECK(Fixed == 1);
}

#define DEFINE_CALLERS(Suffix)                                                 \
  NOSPLIT static void callFirst##Suffix(void) {                                \
    int Z = Zero;                                                              \
    CHECK(first##Suffix(Z + 1, Z + 2) == 12);                                  \
  }                                                                            \
  NOINLINE static void callInts##Suffix(void) {                                \
    int Z = Zero;                                                              \
    ints##Suffix(Z + 12, Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6, Z + 7,      \
                 Z + 8, Z + 9, Z + 10, Z + 11, Z + 12);                        \
  }                                                                            \
  NOINLINE static void callDoubles##Suffix(void) {                             \
    double Z = Zero;                                                           \
    doubles##Suffix(Zero + 12, Z + 0.5, Z + 1.5, Z + 2.5, Z + 3.5, Z + 4.5,    \
                    Z + 5.5, Z + 6.5, Z + 7.5, Z + 8.5, Z + 9.5, Z + 10.5,     \
                    Z + 11.5);                                                 \
  }                                                                            \
  NOINLINE static void callMixed##Suffix(void) {                               \
    int Z = Zero;                                                              \
    Block C = {{3}};                                                           \
    C.I[24] = 4;                                                               \
    Struct S =                                                                 \
        mixed##Suffix(Z + 1, Z + 2, C, Z + 5, Z + 6, Z + 7, Z + 8, Z + 9,      \
                      Z + 10, Z + 11, Z + 12, (long double)(Z + 13), C,        \
                      (long long)(Z + 14), (double)(Z + 15));                  \
    CHECK(S.A[0] == 1 && S.A[4] == 6);                                         \
  }

DEFINE_CALLERS(Small)
DEFINE_CALLERS(Large)

NOINLINE static void callNested(void) {
  int Z = Zero;
  nested(Z + 40, Z + 41, Z + 42, Z + 43, Z + 44, Z + 45, Z + 46, Z + 47, Z + 48,
         Z + 49);
}

NOSPLIT static void callUnused(void) { unused(Zero + 1, 2, 3, 4, 5, 6, 7, 8); }

int main(void) {
  sweep(callFirstSmall, 1024);
  sweep(callFirstLarge, 2048);
  sweep(callIntsSmall, 2048);
  sweep(callIntsLarge, 4096);
  sweep(callDoublesSmall, 2048);
  sweep(callDoublesLarge, 4096);
  sweep(callMixedSmall, 2048);
  sweep(callMixedLarge, 4096);
  sweep(callNested, 4096);
  sweep(callUnused, 2048);
  return report();
}
