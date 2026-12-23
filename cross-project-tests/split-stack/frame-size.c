// The entry check covers the padding of a realigned frame and the arguments
// that the function passes on the stack.

// RUN: %clang_x64 -O0 %s -o %t && %t
// RUN: %clang_x64 -O2 %s -o %t && %t
// RUN: %if split-stack-x86 %{ %clang_x86 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O2 %s -o %t && %t %}

#include "Inputs/split-stack.h"

typedef struct {
  char C[2000];
} Block;

static volatile int Size = 32;
static Block B;

// Checks the caller's stack like checkStack, but with a large stack argument.
NOSPLIT void checkStackArgs(Block Arg, int Line) {
  char *CallerSP = (char *)__builtin_frame_address(0) + 2 * sizeof(void *);
  if (CallerSP < getGuard())
    addError(Line);
  CHECK(Arg.C[0] == B.C[0]);
}

#define DEFINE_REALIGNED(Alignment)                                            \
  NOINLINE static void realigned##Alignment(void) {                            \
    char Buf[300];                                                             \
    __attribute__((aligned(Alignment))) char Aligned[Alignment];               \
    escape(Buf);                                                               \
    escape(Aligned);                                                           \
    CHECK(isAligned(Aligned, Alignment));                                      \
    CHECK_STACK();                                                             \
  }

DEFINE_REALIGNED(32)
DEFINE_REALIGNED(64)
DEFINE_REALIGNED(1024)
DEFINE_REALIGNED(8192)

// The variable-sized array keeps the compiler from reserving the space for the
// outgoing arguments in the prologue.
NOINLINE static void outgoingArgs(void) {
  char Buf[300];
  escape(Buf);
  if (Size == 0) {
    char Dynamic[Size + 1];
    escape(Dynamic);
  }
  checkStackArgs(B, __LINE__);
}

NOINLINE static void realignedOutgoingArgs(void) {
  __attribute__((aligned(512))) char Aligned[512];
  escape(Aligned);
  if (Size == 0) {
    char Dynamic[Size + 1];
    escape(Dynamic);
  }
  checkStackArgs(B, __LINE__);
  CHECK(isAligned(Aligned, 512));
}

// Inline assembly overwrites the register that the compiler would use to access
// the frame, so the function has a different prologue.
NOINLINE void realignedWithClobber(int A, int B, int C, int D, int E, int F,
                                   int G) {
  __attribute__((aligned(512))) char Aligned[512];
  escape(Aligned);
  char Dynamic[Size + 1];
  escape(Dynamic);
#ifdef __x86_64__
  __asm__ volatile("xorl %%ebx, %%ebx" : : : "rbx");
#else
  __asm__ volatile("xorl %%esi, %%esi" : : : "esi");
#endif
  CHECK(isAligned(Aligned, 512));
  CHECK(A == 1 && B == 2 && C == 3 && D == 4 && E == 5 && F == 6 && G == 7);
  CHECK_STACK();
}

NOINLINE static void callRealignedWithClobber(void) {
  int S = Size;
  realignedWithClobber(S - 31, S - 30, S - 29, S - 28, S - 27, S - 26, S - 25);
}

int main(void) {
  B.C[0] = 1;
  sweep(realigned32, 2048);
  sweep(realigned64, 2048);
  sweep(realigned1024, 4096);
  sweep(realigned8192, 32768);
  sweep(outgoingArgs, 8192);
  sweep(realignedOutgoingArgs, 8192);
  sweep(callRealignedWithClobber, 8192);
  return report();
}
