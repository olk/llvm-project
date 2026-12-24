// lld gives a function that calls code without -fsplit-stack 1 MiB of stack for
// this code.

// RUN: %clang --target=x86_64-linux-gnu -fPIC -DORDINARY -O2 -c %s -o %t.o
// RUN: %clang_x64 -fuse-ld=lld -O0 %s %t.o -o %t && %t
// RUN: %clang_x64 -fuse-ld=lld -O2 %s %t.o -o %t && %t
// RUN: %clang_x64 -fuse-ld=lld -O2 -fno-pie -no-pie %s %t.o -o %t && %t
// RUN: %if split-stack-static %{ %clang_x64 -fuse-ld=lld -O2 -static %s %t.o -o %t && %t %}
// RUN: %clang_x64 -fuse-ld=lld -O2 -flto=thin %s %t.o -o %t && %t
// RUN: %clang_x64 -fuse-ld=lld -O2 -flto=full %s %t.o -o %t && %t

// The code can also be in a shared library.
// RUN: %clang_x64 -fuse-ld=lld -O2 -fPIC -shared -Dmain=runTest %s %t.o -o %t.so
// RUN: %clang_x64 -fuse-ld=lld -O2 -DCALLER %s %t.so -o %t && %t

// glibc only uses a shadow stack if the program requests it.
// RUN: %clang --target=x86_64-linux-gnu -fcf-protection=return -DORDINARY -O2 -c %s -o %t.o
// RUN: %clang_x64 -fuse-ld=lld -fcf-protection=return -O2 %s %t.o -o %t
// RUN: env GLIBC_TUNABLES=glibc.cpu.hwcaps=SHSTK %t

// RUN: %clang --target=i386-linux-gnu -DORDINARY -O2 -c %s -o %t.o
// RUN: %if split-stack-x86 %{ %clang_x86 -fuse-ld=lld -O0 %s %t.o -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -fuse-ld=lld -O2 %s %t.o -o %t && %t %}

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

NOINLINE int smallFrame(int X) {
  char Buf[40];
  escape(Buf);
  return ordinary(X) + 1;
}

NOINLINE int largeFrame(int X) {
  char Buf[1000];
  escape(Buf);
  return ordinary(X) + 1;
}

// __morestack_non_split has to recognize the variadic function.
NOINLINE int smallVariadic(int Count, ...) {
  va_list Args;
  va_start(Args, Count);
  int Sum = ordinarySum(Count, Args);
  va_end(Args);
  return Sum + 1;
}

NOINLINE int largeVariadic(int Count, ...) {
  char Buf[1000];
  escape(Buf);
  va_list Args;
  va_start(Args, Count);
  int Sum = ordinarySum(Count, Args);
  va_end(Args);
  return Sum + 1;
}

NOSPLIT static void callFixed(void) {
  CHECK(smallFrame(Zero + 5) == 6);
  CHECK(largeFrame(Zero + 5) == 6);
}

NOINLINE static void callVariadic(void) {
  int Z = Zero;
  CHECK(smallVariadic(Z + 10, Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6, Z + 7,
                      Z + 8, Z + 9, Z + 10) == 56);
  CHECK(largeVariadic(Z + 10, Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6, Z + 7,
                      Z + 8, Z + 9, Z + 10) == 56);
}

int main(void) {
  sweep(callFixed, 20000);
  sweep(callVariadic, 20000);
  return report();
}

#endif
