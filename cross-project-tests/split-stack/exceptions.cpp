// Exceptions unwind the frames of several stack segments, and the stack can
// grow again afterwards.

// i386 is missing because libgcc reserves less stack there than its unwinder
// needs.
// RUN: %clangxx_x64 -O0 %s -o %t && %t
// RUN: %clangxx_x64 -O2 %s -o %t && %t

#include "Inputs/split-stack.h"

static volatile int NumLive;

struct Counter {
  Counter() { NumLive = NumLive + 1; }
  ~Counter() { NumLive = NumLive - 1; }
};

NOINLINE static int recurse(int N) {
  Counter C;
  char Buf[1000];
  escape(Buf);
  CHECK_STACK();
  if (N == 0)
    throw 42;
  return 1 + recurse(N - 1);
}

NOINLINE static void throwAndCatch() {
  for (int Depth = 0; Depth != 12; ++Depth) {
    char *Guard = getGuard();
    int Caught = 0;
    try {
      recurse(Depth);
    } catch (int Value) {
      Caught = Value;
    }
    CHECK(Caught == 42);
    CHECK(NumLive == 0);
    CHECK(getGuard() == Guard);
  }
}

int main() {
  sweep(throwAndCatch, 8192);
  return report();
}
