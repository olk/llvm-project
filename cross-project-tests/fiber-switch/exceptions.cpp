// Exceptions and backtraces work on the stack of a fiber, before and after a
// switch.

// RUN: %if fiber-switch-x64 %{ %clangxx_x64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clangxx_x64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clangxx_x64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clangxx_x64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clangxx_x64 -O2 -fcf-protection=full %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clangxx_x64 -O2 -mretpoline %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clangxx_x86 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clangxx_x86 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clangxx_x86 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clangxx_x86 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clangxx_x86 -O2 -fcf-protection=full %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clangxx_x86 -O2 -mretpoline %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clangxx_macos-x64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clangxx_macos-x64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clangxx_macos-x64 -O2 -fomit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clangxx_macos-x64 -O2 -fcf-protection=full %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clangxx_macos-arm64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clangxx_macos-arm64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clangxx_macos-arm64 -O2 -fomit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clangxx_macos-arm64 -O2 -mbranch-protection=bti %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clangxx_aarch64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clangxx_aarch64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clangxx_aarch64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clangxx_aarch64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clangxx_aarch64 -O2 -mbranch-protection=standard %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clangxx_riscv64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clangxx_riscv64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clangxx_riscv64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clangxx_riscv64 -O2 -march=rv64gcv %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clangxx_riscv64 -O2 -fcf-protection=branch -mcf-branch-label-scheme=unlabeled %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clangxx_loongarch64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clangxx_loongarch64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clangxx_loongarch64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clangxx_loongarch64 -O2 -mlsx %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clangxx_loongarch64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clangxx_s390x -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clangxx_s390x -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clangxx_s390x -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clangxx_s390x -O2 -march=z13 %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clangxx_s390x -O2 -march=z14 %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clangxx_s390x -O2 -mbackchain %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clangxx_s390x -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le %{ %clangxx_ppc64le -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le %{ %clangxx_ppc64le -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le %{ %clangxx_ppc64le -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le %{ %clangxx_ppc64le -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le-power10 %{ %clangxx_ppc64le -O2 -mcpu=power10 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be %{ %clangxx_ppc64be -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be %{ %clangxx_ppc64be -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be %{ %clangxx_ppc64be -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be %{ %clangxx_ppc64be -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be-power10 %{ %clangxx_ppc64be -O2 -mcpu=power10 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clangxx_mips32le -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clangxx_mips32le -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clangxx_mips32le -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clangxx_mips32le -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clangxx_mips32le -O2 -fno-pic -no-pie %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clangxx_mips32be -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clangxx_mips32be -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clangxx_mips32be -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clangxx_mips32be -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clangxx_mips32be -O2 -fno-pic -no-pie %s -o %t && %t %}
// RUN: %if fiber-switch-mips64le %{ %clangxx_mips64le -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-mips64le %{ %clangxx_mips64le -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-mips64le %{ %clangxx_mips64le -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-mips64le %{ %clangxx_mips64le -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-mips64be %{ %clangxx_mips64be -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-mips64be %{ %clangxx_mips64be -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-mips64be %{ %clangxx_mips64be -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-mips64be %{ %clangxx_mips64be -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clangxx_sparc64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clangxx_sparc64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clangxx_sparc64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clangxx_sparc64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clangxx_sparc64 -O2 -mcpu=ultrasparc %s -o %t && %t %}

#include "Inputs/fiber-switch.h"
#include <unwind.h>

static State FiberState;
STACK(Stack);
static int NumDestroyed;

struct Counter {
  ~Counter() { ++NumDestroyed; }
};

static void *resume(void *Fiber) {
  State Self;
  return __builtin_fiber_switch(Self, Fiber, Self);
}

// Suspends the fiber before the exception if Fiber is not null.
NOINLINE static void throwInt(void *&Fiber, int Value) {
  Counter C;
  if (Fiber)
    Fiber = resume(Fiber);
  throw Value;
}

NOINLINE static void catchInt(void *&Fiber, int Value) {
  int Caught = 0;
  NumDestroyed = 0;
  try {
    Counter C;
    throwInt(Fiber, Value);
  } catch (int X) {
    Caught = X;
  }
  CHECK(Caught == Value && NumDestroyed == 2);
}

static _Unwind_Reason_Code countFrame(_Unwind_Context *, void *Arg) {
  int &Count = *static_cast<int *>(Arg);
  return ++Count < 1000 ? _URC_NO_REASON : _URC_NORMAL_STOP;
}

NOINLINE static int countFrames() {
  int Count = 0;
  CHECK(_Unwind_Backtrace(countFrame, &Count) == _URC_END_OF_STACK);
  return Count;
}

ENTRY static void fiber(void *, void *Caller) {
  void *None = nullptr;
  catchInt(None, 1);
  // The backtrace ends with this function.
  int Count = countFrames();
  CHECK(Count > 0 && Count < 5);
  for (int I = 2;; ++I) {
    catchInt(Caller, I);
    CHECK(countFrames() == Count);
  }
}

NOINLINE static void work(void *&Fiber, int Depth) {
  if (Depth != 0) {
    Counter C;
    work(Fiber, Depth - 1);
    return;
  }
  for (int I = 0; I != 10; ++I)
    catchInt(Fiber, I);
}

int main() {
  __builtin_fiber_init(FiberState, Stack + sizeof(Stack), (Entry)fiber);
  void *Fiber = FiberState;
  int Count = countFrames();
  work(Fiber, 0);
  work(Fiber, 10);
  CHECK(countFrames() == Count);
  return 0;
}
