// The entry check covers the padding of a realigned frame and the arguments
// that the function passes on the stack.

// RUN: %if split-stack-x64 %{ %clang_x64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -O2 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O2 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O2 %s -o %t && %t %}
// RUN: %if split-stack-aarch64-sve %{ %clang_aarch64 -march=armv8.2-a+sve -O0 %s -o %t && %t %}
// RUN: %if split-stack-aarch64-sve %{ %clang_aarch64 -march=armv8.2-a+sve -O2 %s -o %t && %t %}

#include "Inputs/split-stack.h"

#ifdef __aarch64__
typedef StackArg Block;
#define CHECK_STACK_ARGS()                                                     \
  checkStackArgs(B, __LINE__, B, TIMES16(B), TIMES16(B))
#else
typedef struct {
  char A[2000];
} Block;
#define CHECK_STACK_ARGS() checkStackArgs(B, __LINE__)
#endif

static volatile int Size = 32;
static Block B;

// Checks the caller's stack like checkStack, but with large stack arguments.
NOSPLIT void checkStackArgs(Block Arg, int Line, ...) {
  va_list Args;
  va_start(Args, Line);
  if (CALLER_SP(Args) < getGuard())
    addError(Line);
  va_end(Args);
  CHECK(Arg.A[0] == B.A[0]);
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
  CHECK_STACK_ARGS();
}

NOINLINE static void realignedOutgoingArgs(void) {
  __attribute__((aligned(512))) char Aligned[512];
  escape(Aligned);
  if (Size == 0) {
    char Dynamic[Size + 1];
    escape(Dynamic);
  }
  CHECK_STACK_ARGS();
  CHECK(isAligned(Aligned, 512));
}

// On x86, inline assembly overwrites the register that the compiler would use to
// access the frame, so the function has a different prologue.
NOINLINE void realignedWithClobber(int A, int B, int C, int D, int E, int F,
                                   int G) {
  __attribute__((aligned(512))) char Aligned[512];
  escape(Aligned);
  char Dynamic[Size + 1];
  escape(Dynamic);
#if defined(__aarch64__)
  __asm__ volatile("mov x20, xzr" : : : "x20");
#elif defined(__x86_64__)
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

#ifdef __ARM_FEATURE_SVE
#include <arm_sve.h>

// The size of this frame depends on the length of the SVE registers.
NOINLINE static void scalable(void) {
  char Buf[300];
  escape(Buf);
  svint8_t Vectors1 = svdup_s8(1), Vectors2 = svdup_s8(2);
  svint8x4_t Vectors3 = svcreate4(Vectors1, Vectors2, Vectors1, Vectors2);
  escape(&Vectors1);
  escape(&Vectors2);
  escape(&Vectors3);
  CHECK_STACK();
  CHECK(svaddv(svptrue_b8(), svget4(Vectors3, 3)) == 2 * (long)svcntb());
}
#endif

int main(void) {
  B.A[0] = 1;
  sweep(realigned32, 2048);
  sweep(realigned64, 2048);
  sweep(realigned1024, 4096);
  sweep(realigned8192, 32768);
  sweep(outgoingArgs, 8192);
  sweep(realignedOutgoingArgs, 8192);
  sweep(callRealignedWithClobber, 8192);
#ifdef __ARM_FEATURE_SVE
  sweep(scalable, 8192);
#endif
  return report();
}
