// Values that are live across a switch survive, although the other fiber changes
// all registers.

// RUN: %clang_x64 -O0 %s -o %t && %t
// RUN: %clang_x64 -O2 %s -o %t && %t
// RUN: %clang_x64 -O2 -fPIC %s -o %t && %t
// RUN: %clang_x64 -O2 -fno-omit-frame-pointer %s -o %t && %t
// RUN: %clang_x64 -O2 -fcf-protection=full %s -o %t && %t
// RUN: %clang_x64 -O2 -mretpoline %s -o %t && %t
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O0 -msse2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -msse2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -fPIC -msse2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -fno-omit-frame-pointer -msse2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -fcf-protection=full -msse2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -mretpoline -msse2 %s -o %t && %t %}

#include "Inputs/fiber-switch.h"

static State Main, Fiber;
STACK(Stack);

#ifdef __x86_64__
#define VECTORS(X)                                                             \
  X(0)                                                                         \
  X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11) X(12) X(13) X(14)   \
      X(15)
#define SET_INTEGERS                                                           \
  "mov $-1, %%rax; mov $-1, %%rbx; mov $-1, %%rcx; mov $-1, %%rdx;"            \
  "mov $-1, %%rsi; mov $-1, %%rdi; mov $-1, %%r8; mov $-1, %%r9;"              \
  "mov $-1, %%r10; mov $-1, %%r11; mov $-1, %%r12; mov $-1, %%r13;"            \
  "mov $-1, %%r14; mov $-1, %%r15;"
#define INTEGERS                                                               \
  "rax", "rbx", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12",   \
      "r13", "r14", "r15"
#else
#define VECTORS(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7)
#define SET_INTEGERS                                                           \
  "mov $-1, %%eax; mov $-1, %%ebx; mov $-1, %%ecx; mov $-1, %%edx;"            \
  "mov $-1, %%esi; mov $-1, %%edi;"
#define INTEGERS "eax", "ebx", "ecx", "edx", "esi", "edi"
#endif
#define SET_XMM(N) "pcmpeqd %%xmm" #N ", %%xmm" #N ";"
#define SET_YMM(N) "vpcmpeqd %%ymm" #N ", %%ymm" #N ", %%ymm" #N ";"
#define XMM(N) , "xmm" #N
#define YMM(N) , "ymm" #N

#define DEFINE_FIBER(Name, Set, Reg, Attr)                                     \
  ENTRY Attr static void Name(void *Self, void *Value) {                       \
    for (;;) {                                                                 \
      __asm__ volatile(SET_INTEGERS VECTORS(Set)                               \
                       :                                                       \
                       :                                                       \
                       : INTEGERS VECTORS(Reg), "memory", "cc");               \
      Value = __builtin_fiber_switch(Self, Value, 0);                          \
    }                                                                          \
  }

#define NUM_ROUNDS 3
#define EACH(I, N)                                                             \
  _Pragma("clang loop unroll(full)") for (int I = 0; I != N; ++I)

typedef double Vector __attribute__((vector_size(32)));

// The compiler keeps the elements of the arrays in registers. There are not
// enough registers for all of them.
#define DEFINE_WORK(Name, NumIntegers, NumOthers, Attr)                        \
  NOINLINE Attr static void Name(int Seed) {                                   \
    int A[NumIntegers];                                                        \
    long long B[NumOthers];                                                    \
    double C[NumOthers];                                                       \
    long double D[NumOthers];                                                  \
    Vector E[NumOthers];                                                       \
    EACH(I, NumIntegers) A[I] = hide(Seed + I);                                \
    EACH(I, NumOthers) {                                                       \
      B[I] = ((long long)hide(Seed) << 32) + I;                                \
      C[I] = hide(Seed) + 0.5 * I;                                             \
      D[I] = hide(Seed) + 0.25 * I;                                            \
      E[I] = (Vector){I, hide(Seed), I, hide(Seed)};                           \
    }                                                                          \
    for (int Round = 0; Round != NUM_ROUNDS; ++Round) {                        \
      __builtin_fiber_switch(Main, Fiber, Main);                               \
      EACH(I, NumIntegers) A[I] += 3 + I;                                      \
      EACH(I, NumOthers) {                                                     \
        B[I] += 5;                                                             \
        C[I] += 1.5;                                                           \
        D[I] += 2.5;                                                           \
        E[I] += (Vector){1, 2, 3, 4};                                          \
      }                                                                        \
    }                                                                          \
    EACH(I, NumIntegers) CHECK(A[I] == Seed + I + NUM_ROUNDS * (3 + I));       \
    EACH(I, NumOthers) {                                                       \
      CHECK(B[I] == ((long long)Seed << 32) + I + NUM_ROUNDS * 5);             \
      CHECK(C[I] == Seed + 0.5 * I + NUM_ROUNDS * 1.5);                        \
      CHECK(D[I] == Seed + 0.25 * I + NUM_ROUNDS * 2.5);                       \
      CHECK(E[I][0] == I + NUM_ROUNDS && E[I][1] == Seed + 2 * NUM_ROUNDS &&   \
            E[I][2] == I + 3 * NUM_ROUNDS &&                                   \
            E[I][3] == Seed + 4 * NUM_ROUNDS);                                 \
    }                                                                          \
  }

#define AVX2 __attribute__((target("avx2")))
DEFINE_FIBER(fiber, SET_XMM, XMM, )
DEFINE_FIBER(fiberAVX, SET_YMM, YMM, AVX2)
DEFINE_WORK(fewValues, 3, 1, )
DEFINE_WORK(manyValues, 14, 6, )
DEFINE_WORK(fewValuesAVX, 3, 1, AVX2)
DEFINE_WORK(manyValuesAVX, 14, 6, AVX2)

int main(void) {
  __builtin_fiber_init(Fiber, Stack + sizeof(Stack), (Entry)fiber);
  fewValues(hide(100));
  manyValues(hide(200));
  if (__builtin_cpu_supports("avx2")) {
    __builtin_fiber_init(Fiber, Stack + sizeof(Stack), (Entry)fiberAVX);
    fewValuesAVX(hide(300));
    manyValuesAVX(hide(400));
  }
  return 0;
}
