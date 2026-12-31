// The state of a suspended fiber can be a local variable of an inline function.
// This is how a class library uses the builtins.

// RUN: %if fiber-switch-x64 %{ %clang_x64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -fcf-protection=full %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -mretpoline %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -fcf-protection=full %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -mretpoline %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clang_macos-x64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clang_macos-x64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clang_macos-x64 -O2 -fomit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clang_macos-x64 -O2 -fcf-protection=full %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clang_macos-arm64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clang_macos-arm64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clang_macos-arm64 -O2 -fomit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clang_macos-arm64 -O2 -mbranch-protection=standard %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clang_aarch64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clang_aarch64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clang_aarch64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clang_aarch64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clang_aarch64 -O2 -mbranch-protection=standard %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clang_riscv64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clang_riscv64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clang_riscv64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clang_riscv64 -O2 -march=rv64gcv %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clang_riscv64 -O2 -fcf-protection=branch -mcf-branch-label-scheme=unlabeled %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clang_loongarch64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clang_loongarch64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clang_loongarch64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clang_loongarch64 -O2 -mlsx %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clang_loongarch64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O2 -march=z13 %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O2 -march=z14 %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O2 -mbackchain %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le %{ %clang_ppc64le -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le %{ %clang_ppc64le -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le %{ %clang_ppc64le -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le %{ %clang_ppc64le -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le-power10 %{ %clang_ppc64le -O2 -mcpu=power10 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be %{ %clang_ppc64be -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be %{ %clang_ppc64be -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be %{ %clang_ppc64be -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be %{ %clang_ppc64be -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be-power10 %{ %clang_ppc64be -O2 -mcpu=power10 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clang_mips32le -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clang_mips32le -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clang_mips32le -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clang_mips32le -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clang_mips32le -O2 -fno-pic -no-pie %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clang_mips32be -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clang_mips32be -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clang_mips32be -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clang_mips32be -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clang_mips32be -O2 -fno-pic -no-pie %s -o %t && %t %}
// RUN: %if fiber-switch-mips64le %{ %clang_mips64le -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-mips64le %{ %clang_mips64le -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-mips64le %{ %clang_mips64le -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-mips64le %{ %clang_mips64le -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-mips64be %{ %clang_mips64be -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-mips64be %{ %clang_mips64be -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-mips64be %{ %clang_mips64be -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-mips64be %{ %clang_mips64be -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clang_sparc64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clang_sparc64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clang_sparc64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clang_sparc64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clang_sparc64 -O2 -mcpu=ultrasparc %s -o %t && %t %}

#include "Inputs/fiber-switch.h"

#define MAX 11

static char Stacks[MAX + 1][64 * 1024] __attribute__((aligned(16)));
static int Arg, Result;

ENTRY static void fibonacci(void *Self, void *Caller);

// Suspends the running fiber and returns the state of the one that resumes it.
static inline void *resume(void *Fiber) {
  State Self;
  return __builtin_fiber_switch(Self, Fiber, Self);
}

// Computes a Fibonacci number in a new fiber, which suspends once.
static inline int call(int N) {
  State New;
  __builtin_fiber_init(New, Stacks[N] + sizeof(Stacks[N]), (Entry)fibonacci);
  Arg = N;
  void *Fiber = resume(New);
  CHECK(Arg == -N);
  CHECK(resume(Fiber) == 0);
  return Result;
}

ENTRY static void fibonacci(void *Self, void *Caller) {
  int N = Arg;
  int Sum = N < 2 ? N : call(N - 1) + call(N - 2);
  Arg = -N;
  Caller = resume(Caller);
  Result = Sum;
  __builtin_fiber_jump(Caller, 0);
}

int main(void) {
  CHECK(call(MAX) == 89);
  return 0;
}
