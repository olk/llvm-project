// The order in which fibers run and the values that they pass to each other.

// RUN: %if fiber-switch-x64 %{ %clang_x64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -mcmodel=large %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -mlvi-cfi %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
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
#include <string.h>

static State Main, First, Second;
STACK(FirstStack);
STACK(SecondStack);
static int Step;

NOINLINE static void start(void *Fiber, char *Stack, size_t Size, void *Func) {
  __builtin_fiber_init(Fiber, Stack + Size, (Entry)Func);
}

ENTRY static void first(void *Self, void *Value) {
  CHECK(Self == First && Value == &Step && ++Step == 1);
  Value = __builtin_fiber_switch(First, Main, FirstStack);
  CHECK(Value == Second && ++Step == 4);
  __builtin_fiber_jump(Main, First);
}

ENTRY static void last(void *Self, void *Value) {
  CHECK(Self == First && Value == SecondStack && ++Step == 7);
  // The fiber that ended does not need its stack any more.
  memset(SecondStack, 0xff, sizeof(SecondStack));
  __builtin_fiber_jump(Main, 0);
}

ENTRY static void second(void *Self, void *Value) {
  CHECK(Self == Second && Value == 0 && ++Step == 3);
  // Resume the other fiber directly.
  Value = __builtin_fiber_switch(Second, First, Second);
  CHECK(Value == Main && ++Step == 6);
  // The last action of this fiber is to start another one.
  start(First, FirstStack, sizeof(FirstStack), last);
  __builtin_fiber_jump(First, SecondStack);
}

int main(void) {
  start(First, FirstStack, sizeof(FirstStack), first);
  start(Second, SecondStack, sizeof(SecondStack), second);
  CHECK(Step == 0);
  CHECK(__builtin_fiber_switch(Main, First, &Step) == FirstStack);
  CHECK(++Step == 2);
  CHECK(__builtin_fiber_switch(Main, Second, 0) == First);
  CHECK(++Step == 5);
  CHECK(__builtin_fiber_switch(Main, Second, Main) == 0);
  CHECK(++Step == 8);
  return 0;
}
