// The new stack segment has room for the arguments that __morestack copies to
// it, also if it is a segment that was allocated earlier for less.

// RUN: %if split-stack-x64 %{ %clang_x64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -O2 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O2 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O2 %s -o %t && %t %}

#include "Inputs/split-stack.h"

#ifdef __aarch64__
typedef StackArg Block;
#define BLOCKS(X) TIMES16(TIMES4(X, X, X, X, X, X))
#else
typedef struct {
  char A[24000];
} Block;
#define BLOCKS(X) X
#endif
enum { LastIndex = sizeof(Block) / sizeof(((Block *)0)->A[0]) - 1 };

static Block B;

NOINLINE static void useSmallSegment(void) {
  char Buf[300];
  escape(Buf);
}

NOINLINE void takeBlocks(BLOCKS(Block), int First, Block Arg, int Last) {
  char Buf[300];
  escape(Buf);
  CHECK(First == Arg.A[0] && Arg.A[LastIndex] == Last);
  CHECK_STACK();
}

NOINLINE static void run(void) {
  takeBlocks(BLOCKS(B), B.A[0], B, B.A[LastIndex]);
}

int main(void) {
  B.A[0] = 1;
  B.A[LastIndex] = 2;
  // This leaves a small segment for the first call of takeBlocks that needs one.
  sweep(useSmallSegment, 512);
  sweep(run, 65536);
  return report();
}
