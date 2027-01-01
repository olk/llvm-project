// A signal handler can unwind the stack at each instruction of a function, also
// between the stack check and the call of __morestack.

// RUN: %if split-stack-x64 %{ %clang_x64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -O2 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O2 %s -o %t && %t %}

// Only x86 has a trap flag that a program can set.
// REQUIRES: split-stack-x64 || split-stack-x86

#define _GNU_SOURCE
#include "Inputs/split-stack.h"
#include <signal.h>
#include <ucontext.h>
#include <unwind.h>
#include <x86intrin.h>

#ifdef __x86_64__
enum { PC = REG_RIP };
#else
enum { PC = REG_EIP };
#endif
enum { TrapFlag = 0x100 };

// The handler checks the functions in this section.
#define STEPPED __attribute__((section("stepped")))
extern char __start_stepped[], __stop_stepped[];

NOSPLIT static int isStepped(char *Address) {
  return Address >= __start_stepped && Address < __stop_stepped;
}

// lld takes a function that refers to __morestack for one that calls it.
extern char __morestack[] __attribute__((visibility("hidden")));
static char *volatile Morestack = __morestack;

static volatile int Zero;
static volatile int NumSteps, NumMorestackCalls;
static volatile unsigned long StepCFA;

NOINLINE STEPPED static int small(int A, int B, int C, int D, int E, int F,
                                  int G) {
  char Buf[50];
  escape(Buf);
  return A + B + C + D + E + F + G;
}

NOINLINE STEPPED static int large(int A, int B, int C, int D, int E, int F,
                                  int G) {
  char Buf[3000];
  escape(Buf);
  return A + B + C + D + E + F + G;
}

NOINLINE STEPPED static int variadic(int N, ...) {
  char Buf[1000];
  escape(Buf);
  va_list Args;
  va_start(Args, N);
  int Sum = 0;
  while (N-- > 0)
    Sum += va_arg(Args, int);
  va_end(Args);
  return Sum;
}

NOSPLIT static void step(void) {
  int Z = Zero;
  StepCFA = (unsigned long)__builtin_dwarf_cfa();
  __writeeflags(__readeflags() | TrapFlag);
  int Sum = small(Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6, Z + 7);
  __writeeflags(__readeflags() | TrapFlag);
  Sum += large(Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6, Z + 7);
  __writeeflags(__readeflags() | TrapFlag);
  Sum += variadic(7, Z + 1, Z + 2, Z + 3, Z + 4, Z + 5, Z + 6, Z + 7);
  __writeeflags(__readeflags() & ~TrapFlag);
  CHECK(Sum == 3 * 28);
}

// Expects step as the caller, with the right CFA.
typedef struct {
  int FramesAfterStepped;
  int Found;
} UnwindState;

NOSPLIT static _Unwind_Reason_Code visitFrame(struct _Unwind_Context *Context,
                                              void *Arg) {
  UnwindState *State = (UnwindState *)Arg;
  char *Address = (char *)_Unwind_GetIP(Context);
  if (isStepped(Address)) {
    State->FramesAfterStepped = 1;
    return _URC_NO_REASON;
  }
  switch (State->FramesAfterStepped) {
  case 0: // The handler.
    return _URC_NO_REASON;
  case 1:
    State->FramesAfterStepped = 2;
    State->Found = _Unwind_FindEnclosingFunction(Address) == (void *)step;
    return _URC_NO_REASON;
  default:
    if (_Unwind_GetCFA(Context) != StepCFA)
      State->Found = 0;
    return _URC_END_OF_STACK;
  }
}

NOSPLIT static void handleTrap(int Signal, siginfo_t *Info, void *Context) {
  greg_t *Regs = ((ucontext_t *)Context)->uc_mcontext.gregs;
  char *Address = (char *)Regs[PC];
  if (isStepped(Address)) {
    UnwindState State = {0, 0};
    _Unwind_Backtrace(visitFrame, &State);
    CHECK(State.Found);
    ++NumSteps;
  } else if (Address == Morestack) {
    // It blocks signals, and a blocked trap ends the program.
    Regs[REG_EFL] &= ~TrapFlag;
    ++NumMorestackCalls;
  }
}

int main(void) {
  static char SignalStack[256 * 1024];
  stack_t Stack = {SignalStack, 0, sizeof(SignalStack)};
  CHECK(sigaltstack(&Stack, 0) == 0);
  struct sigaction Action = {0};
  Action.sa_sigaction = handleTrap;
  Action.sa_flags = SA_SIGINFO | SA_ONSTACK;
  CHECK(sigaction(SIGTRAP, &Action, 0) == 0);

  sweep(step, 8192);
  CHECK(NumSteps > 0 && NumMorestackCalls > 0);
  return report();
}
