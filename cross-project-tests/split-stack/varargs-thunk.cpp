// The thunks of variadic virtual functions pass on all arguments, although the
// compiler does not know how many there are.

// RUN: %if split-stack-x64 %{ %clangxx_x64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clangxx_x64 -O2 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clangxx_x86 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clangxx_x86 -O2 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clangxx_aarch64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clangxx_aarch64 -O2 %s -o %t && %t %}

#include "Inputs/split-stack.h"
#include <stdarg.h>

struct First {
  virtual void other() {}
  long Data = 1;
};

struct Base {
  virtual void ints(int Count, ...) = 0;
  virtual void doubles(int Count, ...) = 0;
};

struct Derived : First, virtual Base {
  long Data = 42;
  NOINLINE void ints(int Count, ...) override;
  NOINLINE void doubles(int Count, ...) override;
};

void Derived::ints(int Count, ...) {
  char Buf[1000];
  escape(Buf);
  CHECK(Data == 42);
  va_list Args;
  va_start(Args, Count);
  for (int I = 0; I != Count; ++I)
    CHECK(va_arg(Args, int) == I);
  va_end(Args);
  CHECK_STACK();
}

void Derived::doubles(int Count, ...) {
  CHECK(Data == 42);
  va_list Args;
  va_start(Args, Count);
  for (int I = 0; I != Count; ++I)
    CHECK(va_arg(Args, double) == I);
  va_end(Args);
}

static Derived Object;
static Base *volatile Pointer = &Object;

NOINLINE static void callInts() {
  Pointer->ints(12, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11);
}

NOINLINE static void callDoubles() {
  Pointer->doubles(12, 0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0,
                   11.0);
}

int main() {
  sweep(callInts, 4096);
  sweep(callDoubles, 4096);
  return report();
}
