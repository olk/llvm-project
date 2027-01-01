// lld gives a function that calls code without -fsplit-stack 1 MiB of stack for
// this code.

// RUN: %if split-stack-x64 %{ %clang_x64 -fno-split-stack -fPIC -DORDINARY -O2 -c %s -o %t.o %}
// RUN: %if split-stack-x64 %{ %clang_x64 -fuse-ld=lld -O0 %s %t.o -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -fuse-ld=lld -O2 %s %t.o -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -fuse-ld=lld -O2 -fno-pie -no-pie %s %t.o -o %t && %t %}
// RUN: %if split-stack-static-x64 %{ %clang_x64 -fuse-ld=lld -O2 -static %s %t.o -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -fuse-ld=lld -O2 -flto=thin %s %t.o -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -fuse-ld=lld -O2 -flto=full %s %t.o -o %t && %t %}

// The code can also be in a shared library.
// RUN: %if split-stack-x64 %{ %clang_x64 -fuse-ld=lld -O2 -fPIC -shared -Dmain=runTest %s %t.o -o %t.so %}
// RUN: %if split-stack-x64 %{ %clang_x64 -fuse-ld=lld -O2 -DCALLER %s %t.so -o %t && %t %}

// glibc only uses a shadow stack if the program requests it.
// RUN: %if split-stack-x64 %{ %clang_x64 -fno-split-stack -fcf-protection=return -DORDINARY -O2 -c %s -o %t.o %}
// RUN: %if split-stack-x64 %{ %clang_x64 -fuse-ld=lld -fcf-protection=return -O2 %s %t.o -o %t %}
// RUN: %if split-stack-x64 %{ env GLIBC_TUNABLES=glibc.cpu.hwcaps=SHSTK %t %}

// RUN: %if split-stack-x86 %{ %clang_x86 -fno-split-stack -DORDINARY -O2 -c %s -o %t.o %}
// RUN: %if split-stack-x86 %{ %clang_x86 -fuse-ld=lld -O0 %s %t.o -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -fuse-ld=lld -O2 %s %t.o -o %t && %t %}

// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -fno-split-stack -fPIC -DORDINARY -O2 -c %s -o %t.o %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -fuse-ld=lld -O0 %s %t.o -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -fuse-ld=lld -O2 %s %t.o -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -fuse-ld=lld -O2 -mbranch-protection=standard %s %t.o -o %t && %t %}
// RUN: %if split-stack-static-aarch64 %{ %clang_aarch64 -fuse-ld=lld -O2 -fno-pie -mcmodel=large -static %s %t.o -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -fuse-ld=lld -O2 -flto=thin %s %t.o -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -fuse-ld=lld -O2 -fPIC -shared -Dmain=runTest %s %t.o -o %t.so %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -fuse-ld=lld -O2 -DCALLER %s %t.so -o %t && %t %}

#ifdef ORDINARY

#include <stdarg.h>

int ordinary(int X) {
  char Buf[1000000];
  __asm__ volatile("" : : "r"(Buf) : "memory");
  Buf[0] = (char)X;
  __asm__ volatile("" : : "r"(Buf) : "memory");
  return Buf[0];
}

int ordinarySum(int Count, va_list Args) {
  int Sum = 0;
  while (Count-- != 0)
    Sum += va_arg(Args, int);
  return ordinary(Sum);
}

#elif defined(CALLER)

int runTest(void);

int main(void) { return runTest(); }

#else

#include "Inputs/split-stack.h"
#include <stdarg.h>

int ordinary(int X);
int ordinarySum(int Count, va_list Args);

static volatile int Zero;

// Every function calls itself once, so that it can also run with enough stack.
// __morestack_non_split has to recognize the variadic function.
#define DEFINE_FUNCTIONS(Name, Size)                                           \
  NOINLINE int fixed##Name(int Depth, int X) {                                 \
    char Buf[Size];                                                            \
    escape(Buf);                                                               \
    int Result = Depth ? fixed##Name(Depth - 1, X) : ordinary(X);              \
    escape(Buf);                                                               \
    return Result + 1;                                                         \
  }                                                                            \
  NOINLINE int variadic##Name(int Depth, int Count, ...) {                     \
    char Buf[Size];                                                            \
    escape(Buf);                                                               \
    va_list Args;                                                              \
    va_start(Args, Count);                                                     \
    int Result = ordinarySum(Count, Args);                                     \
    va_end(Args);                                                              \
    int Z = Zero;                                                              \
    if (Depth)                                                                 \
      Result -= variadic##Name(Depth - 1, Z + 10, Z + 1, Z + 2, Z + 3, Z + 4,  \
                               Z + 5, Z + 6, Z + 7, Z + 8, Z + 9, Z + 10);     \
    escape(Buf);                                                               \
    return Result + 1;                                                         \
  }                                                                            \
  NOSPLIT static void callFixed##Name(void) {                                  \
    CHECK(fixed##Name(1, Zero + 5) == 7);                                      \
  }                                                                            \
  NOINLINE static void callVariadic##Name(void) {                              \
    int Z = Zero;                                                              \
    CHECK(variadic##Name(Z + 1, Z + 11, Z + 1, Z + 2, Z + 3, Z + 4, Z + 5,     \
                         Z + 6, Z + 7, Z + 8, Z + 9, Z + 10, Z + 11) == 11);   \
  }

DEFINE_FUNCTIONS(Small, 40)
DEFINE_FUNCTIONS(Large, 1000)
// On AArch64, the stack check cannot ask for the size of this frame plus 1 MiB,
// so lld lets it call __morestack_non_split.
DEFINE_FUNCTIONS(Huge, 20000000)

// Leaves a segment that is large enough for two calls of each function.
NOINLINE static void allocateLargeSegment(void) {
  char Buf[50000000];
  escape(Buf);
}

NOINLINE static void runAll(void) {
  sweep(callFixedSmall, 20000);
  sweep(callVariadicSmall, 20000);
  sweep(callFixedLarge, 20000);
  sweep(callVariadicLarge, 20000);
  sweep(callFixedHuge, 2000);
  sweep(callVariadicHuge, 2000);
}

int main(void) {
  runAll();
  allocateLargeSegment();
  runAll();
  return report();
}

#endif
