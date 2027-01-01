// The entry check goes before the probes of -fstack-clash-protection, also if
// they form a loop that realigns the stack. On AArch64, dynamic allocas have
// probes, too.

// RUN: %if split-stack-x64 %{ %clang_x64 -fstack-clash-protection -O0 %s -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -fstack-clash-protection -O2 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -fstack-clash-protection -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -fstack-clash-protection -O2 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -fstack-clash-protection -O0 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -fstack-clash-protection -O2 %s -o %t && %t %}

#include "Inputs/split-stack.h"

static volatile int Zero;

#define DEFINE_FUNCTION(Name, Size, Alignment)                                 \
  NOINLINE int Name(int A, int B, int C, int D, int E, int F) {                \
    __attribute__((aligned(Alignment))) char Buf[Size];                        \
    escape(Buf);                                                               \
    CHECK(isAligned(Buf, Alignment));                                          \
    CHECK(A == 1 && B == 2 && C == 3 && D == 4 && E == 5 && F == 6);           \
    CHECK_STACK();                                                             \
    return A + F;                                                              \
  }

DEFINE_FUNCTION(small, 300, 16)
DEFINE_FUNCTION(large, 20000, 16)
DEFINE_FUNCTION(realigned, 20000, 8192)

NOSPLIT static void callSmall(void) {
  int Z = Zero;
  CHECK(small(Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6) == 7);
}

NOSPLIT static void callLarge(void) {
  int Z = Zero;
  CHECK(large(Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6) == 7);
}

NOSPLIT static void callRealigned(void) {
  int Z = Zero;
  CHECK(realigned(Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6) == 7);
}

#ifdef __aarch64__
#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <sys/mman.h>

enum { OtherSize = 1 << 20, GuardSize = 1 << 16, StackSize = 1 << 18 };

// The stack of a thread, below it a guard, and below that other memory.
static char *Memory;
static sigjmp_buf Env;

// pthread_create without the wrapper that sets the limit of the new thread.
int __real_pthread_create(pthread_t *, const pthread_attr_t *,
                          void *(*)(void *), void *);

NOSPLIT static void handleFault(int Signal, siginfo_t *Info, void *Context) {
  char *Address = (char *)Info->si_addr;
  CHECK(Address >= Memory + OtherSize);
  CHECK(Address < Memory + OtherSize + GuardSize);
  siglongjmp(Env, 1);
}

NOINLINE static void writeBelow(long Size) {
  char *Buf = (char *)__builtin_alloca(Size);
  escape(Buf);
  Buf[0] = 1;
  escape(Buf);
}

// Without a limit, the stack does not grow. An alloca that is too large has to
// hit the guard, and not the memory below it.
static void *runWithoutLimit(void *HandlerStack) {
  CHECK(getGuard() == 0);
  stack_t Stack = {0};
  Stack.ss_sp = HandlerStack;
  Stack.ss_size = StackSize;
  CHECK(sigaltstack(&Stack, 0) == 0);
  if (sigsetjmp(Env, 1) == 0) {
    writeBelow(StackSize + 2 * GuardSize + Zero);
    CHECK(!"no fault");
  }
  return 0;
}

static void testThreadWithoutLimit(void) {
  Memory =
      (char *)mmap(0, OtherSize + GuardSize + 2 * StackSize,
                   PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  CHECK(Memory != MAP_FAILED);
  CHECK(mprotect(Memory + OtherSize, GuardSize, PROT_NONE) == 0);
  char *Stack = Memory + OtherSize + GuardSize;

  struct sigaction Action = {0};
  Action.sa_sigaction = handleFault;
  Action.sa_flags = SA_SIGINFO | SA_ONSTACK;
  CHECK(sigaction(SIGSEGV, &Action, 0) == 0);

  pthread_t Thread;
  pthread_attr_t Attr;
  pthread_attr_init(&Attr);
  CHECK(pthread_attr_setstack(&Attr, Stack, StackSize) == 0);
  CHECK(__real_pthread_create(&Thread, &Attr, runWithoutLimit,
                              Stack + StackSize) == 0);
  pthread_join(Thread, 0);
  signal(SIGSEGV, SIG_DFL);
}
#endif

int main(void) {
  sweep(callSmall, 1024);
  sweep(callLarge, 32768);
  sweep(callRealigned, 65536);
#ifdef __aarch64__
  testThreadWithoutLimit();
#endif
  return report();
}
