// The new stack segment has room for the arguments that __morestack copies to
// it, also if it is a segment that was allocated earlier for less.

// FIXME: libgcc ignores the arguments if it reuses a segment.
// XFAIL: *

// RUN: %clang_x64 -O0 %s -o %t && %t
// RUN: %clang_x64 -O2 %s -o %t && %t
// RUN: %if split-stack-x86 %{ %clang_x86 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O2 %s -o %t && %t %}

#include "Inputs/split-stack.h"

typedef struct {
  char C[24000];
} Block;

static Block B;

// Leaves a small segment for the next function that needs one.
NOINLINE static void useSmallSegment(void) {
  char Buf[300];
  escape(Buf);
}

NOINLINE void takeBlock(int First, Block Arg, int Last) {
  char Buf[300];
  escape(Buf);
  CHECK(First == Arg.C[0] && Arg.C[23999] == Last);
  CHECK_STACK();
}

NOINLINE static void run(void) {
  callAt(useSmallSegment, 0);
  takeBlock(B.C[0], B, B.C[23999]);
}

int main(void) {
  B.C[0] = 1;
  B.C[23999] = 2;
  sweep(run, 65536);
  return report();
}
