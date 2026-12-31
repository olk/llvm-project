// A function with a variable-length array and an over-aligned variable uses a
// base pointer to find its local variables. A switch does not preserve this
// register, and neither the function nor its callers may notice that.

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

static State Main, Fiber;
STACK(Stack);

#define ALIGNED(P) (((__UINTPTR_TYPE__)(P) & 63) == 0)

ENTRY static void fiber(void *Self, void *Value) {
  for (int Round = 1;; ++Round) {
    int Size = hide(Round % 8) + 3;
    int Array[Size];
    __attribute__((aligned(64))) int Aligned[16];
    for (int I = 0; I != Size; ++I)
      Array[I] = hide(I * Round);
    Aligned[3] = Round;
    escape(Array);
    escape(Aligned);
    Value = __builtin_fiber_switch(Self, Value, Self);
    CHECK(ALIGNED(Aligned) && Aligned[3] == Round);
    for (int I = 0; I != Size; ++I)
      CHECK(Array[I] == I * Round);
  }
}

NOINLINE static int work(int Size, int A, int B, int C, long double X,
                         double Y) {
  __attribute__((aligned(64))) int Aligned[16];
  int Array[Size];
  for (int I = 0; I != 16; ++I)
    Aligned[I] = hide(A + I);
  for (int I = 0; I != Size; ++I)
    Array[I] = hide(B * I);
  escape(Aligned);
  escape(Array);
  X *= 3;
  Y *= 5;
  int Sum = 0;
  for (int Round = 0; Round != 12; ++Round) {
    if (Round % 3 != 0) {
      __builtin_fiber_switch(Main, Fiber, Main);
      Sum += Round;
    }
    CHECK(ALIGNED(Aligned));
    for (int I = 0; I != 16; ++I)
      CHECK(Aligned[I] == A + I);
    for (int I = 0; I != Size; ++I)
      CHECK(Array[I] == B * I);
    CHECK(X == 5.25L && Y == 12.5 && hide(C) == 9);
  }
  return Sum;
}

int main(void) {
  __builtin_fiber_init(Fiber, Stack + sizeof(Stack), (Entry)fiber);
  for (int Size = 1; Size != 40; ++Size)
    CHECK(work(Size, 100 + Size, 7, hide(9), 1.75L, 2.5) == 48);
  return 0;
}
