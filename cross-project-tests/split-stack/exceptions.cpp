// Exceptions unwind the frames of several stack segments, and the stack can
// grow again afterwards.

// RUN: %if split-stack-x64 %{ %clangxx_x64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clangxx_x64 -O2 %s -o %t && %t %}

// glibc only uses a shadow stack if the program requests it.
// RUN: %if split-stack-x64 %{ %clangxx_x64 -fuse-ld=lld -fcf-protection=full -O2 %s -o %t %}
// RUN: %if split-stack-x64 %{ env GLIBC_TUNABLES=glibc.cpu.hwcaps=SHSTK %t %}

// On i386, the unwinder needs more stack than libgcc reserves for code without
// an entry check. lld gives enough stack to the functions that call it.
// RUN: %if split-stack-x86 %{ %clangxx_x86 -fuse-ld=lld -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clangxx_x86 -fuse-ld=lld -O2 %s -o %t && %t %}

// RUN: %if split-stack-aarch64 %{ %clangxx_aarch64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clangxx_aarch64 -O2 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clangxx_aarch64 -O2 -mbranch-protection=standard %s -o %t && %t %}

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

NOINLINE static void throwInt() { throw 42; }

static bool NearGuard;

// The entry check of x86 lets a small frame go below the guard, that of AArch64
// up to the guard. lld does not change the check, because this function only
// calls split-stack code.
NOINLINE static void callThrowInt() {
  char Buf[200];
  escape(Buf);
#ifdef __aarch64__
  const int Distance = 64;
#else
  const int Distance = 0;
#endif
  if (Buf < getGuard() + Distance)
    NearGuard = true;
  throwInt();
}

// Moves the stack pointer to about Room bytes above the guard and throws.
NOINLINE static void throwAt(long Room) {
  long Available = (char *)__builtin_frame_address(0) - getGuard();
  escape(__builtin_alloca(Available - Room));
  callThrowInt();
}

// The function that throws needs a new segment, but its callers are at the very
// end of the old one.
NOINLINE static void throwAtSegmentEnd() {
  for (long Room = 4096; Room >= 0; Room -= 16) {
    int Caught = 0;
    try {
      throwAt(Room);
    } catch (int Value) {
      Caught = Value;
    }
    CHECK(Caught == 42);
  }
  CHECK(NearGuard);
}

int main() {
  sweep(throwAndCatch, 8192);
  callAt(throwAtSegmentEnd, 0);
  return report();
}
