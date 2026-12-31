// A thunk for indirect branches writes below the stack pointer of the fiber that
// it resumes. A function that switches must not keep local variables there,
// although it does not call another function. LLVM uses no red zone on AArch64,
// but the test still checks that the locals of a leaf function survive a switch.

// RUN: %if fiber-switch-x64 %{ %clang_x64 -O0 -mretpoline %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -mretpoline %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clang_macos-x64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clang_macos-x64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clang_macos-x64 -O2 -fomit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clang_macos-arm64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clang_macos-arm64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clang_aarch64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clang_aarch64 -O2 %s -o %t && %t %}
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

static State Main, Fiber;
STACK(Stack);

ENTRY static void fiber(void *Self, void *Value) {
  for (;;)
    Value = __builtin_fiber_switch(Self, Value, Self);
}

NOINLINE static int leaf(int Seed) {
  volatile int Array[8];
  for (int I = 0; I != 8; ++I)
    Array[I] = Seed + I;
  __builtin_fiber_switch(Main, Fiber, Main);
  int Sum = 0;
  for (int I = 0; I != 8; ++I)
    Sum += Array[I];
  return Sum;
}

int main(void) {
  __builtin_fiber_init(Fiber, Stack + sizeof(Stack), (Entry)fiber);
  CHECK(leaf(100) == 8 * 100 + 28);
  CHECK(leaf(200) == 8 * 200 + 28);
  return 0;
}
