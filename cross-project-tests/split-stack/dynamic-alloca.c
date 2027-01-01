// Dynamic allocas are aligned, wherever their memory comes from, and leave room
// for the arguments that the function passes on the stack.

// RUN: %if split-stack-x64 %{ %clang_x64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -O2 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O2 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O2 %s -o %t && %t %}

#include "Inputs/split-stack.h"

#ifdef __aarch64__
typedef StackArg Block;
#define CHECK_STACK_ARGS()                                                     \
  checkStackArgs(B, __LINE__, B, TIMES16(TIMES4(B, B, B)))
#else
typedef struct {
  char A[24000];
} Block;
#define CHECK_STACK_ARGS() checkStackArgs(B, __LINE__)
#endif

static volatile int Size;
static Block B;

NOINLINE static long sum(char *P, int N) {
  long Result = 0;
  for (int I = 0; I != N; ++I)
    Result += P[I];
  return Result;
}

NOINLINE static void fill(char *P, int N, char Value) {
  for (int I = 0; I != N; ++I)
    P[I] = Value;
}

#define DEFINE_ALIGNED(Alignment)                                              \
  NOINLINE static void aligned##Alignment(void) {                              \
    char Buf[300];                                                             \
    escape(Buf);                                                               \
    int N = Size;                                                              \
    __attribute__((aligned(Alignment))) char First[N];                         \
    fill(First, N, 1);                                                         \
    __attribute__((aligned(Alignment))) char Second[N + 1];                    \
    fill(Second, N + 1, 2);                                                    \
    CHECK(isAligned(First, Alignment));                                        \
    CHECK(isAligned(Second, Alignment));                                       \
    CHECK(sum(First, N) == N && sum(Second, N + 1) == 2 * (N + 1));            \
    CHECK_STACK();                                                             \
  }

DEFINE_ALIGNED(1)
DEFINE_ALIGNED(16)
DEFINE_ALIGNED(32)
DEFINE_ALIGNED(256)
DEFINE_ALIGNED(4096)

// Checks the caller's stack like checkStack, but with large stack arguments.
NOSPLIT void checkStackArgs(Block Arg, int Line, ...) {
  va_list Args;
  va_start(Args, Line);
  if (CALLER_SP(Args) < getGuard())
    addError(Line);
  va_end(Args);
  CHECK(Arg.A[0] == B.A[0]);
}

NOINLINE static void outgoingArgs(void) {
  char Buf[300];
  escape(Buf);
  int N = Size;
  char Dynamic[N];
  fill(Dynamic, N, 1);
  CHECK_STACK_ARGS();
  CHECK(sum(Dynamic, N) == N);
}

// On i386, the stack pointer minus this size is in the other half of the
// address space.
NOINLINE static void huge(void) {
  char Buf[300];
  escape(Buf);
  unsigned long N = Size * 1024UL * 1024UL;
  char Dynamic[N];
  Dynamic[0] = 1;
  Dynamic[N - 1] = 2;
  escape(Dynamic);
  CHECK(Dynamic[0] == 1 && Dynamic[N - 1] == 2);
  CHECK_STACK();
}

int main(void) {
  B.A[0] = 1;
  Size = 100;
  sweep(aligned1, 2048);
  sweep(aligned16, 2048);
  sweep(aligned32, 2048);
  sweep(aligned256, 4096);
  sweep(aligned4096, 32768);
  Size = 1000;
  sweep(outgoingArgs, 32768);
  Size = 2000;
  callAt(huge, 0);
  return report();
}
