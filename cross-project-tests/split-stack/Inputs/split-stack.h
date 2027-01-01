//===-- split-stack.h - Helpers for the -fsplit-stack tests -----*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// The entry check of a -fsplit-stack function compares the stack pointer with
// the guard, a per-thread limit. The helpers here call a function at every
// distance from the guard, and check that it stays above the limit it asked
// for.
//
//===----------------------------------------------------------------------===//

#ifndef SPLIT_STACK_H
#define SPLIT_STACK_H

#include <stdarg.h>
#include <stdio.h>

#define NOINLINE __attribute__((noinline))
// A function without an entry check. The linker still treats a call to it as a
// call to split-stack code, so it does not give the caller more stack.
#define NOSPLIT __attribute__((noinline, no_split_stack))
#define UNUSED __attribute__((unused))

static volatile int NumErrors;
static volatile int FirstErrorLine;
static volatile long MaxOverrun;

NOSPLIT static void addError(int Line) {
  if (NumErrors++ == 0)
    FirstErrorLine = Line;
}

#define CHECK(Cond) ((Cond) ? (void)0 : addError(__LINE__))

// Keeps the memory that P points to, and everything stored in it, alive.
__attribute__((always_inline)) static inline void escape(void *P) {
  __asm__ volatile("" : : "r"(P) : "memory");
}

// Reads the address at run time, because the compiler takes the alignment that
// a variable asks for as given.
UNUSED NOSPLIT static int isAligned(void *P, unsigned long Alignment) {
  __asm__ volatile("" : "+r"(P));
  return (unsigned long)P % Alignment == 0;
}

NOSPLIT static char *getGuard(void) {
  char *Guard;
#if defined(__aarch64__)
  __asm__ volatile("mrs %0, tpidr_el0\n\tldr %0, [%0, #8]" : "=r"(Guard));
#elif defined(__x86_64__)
  __asm__ volatile("movq %%fs:0x70, %0" : "=r"(Guard));
#else
  __asm__ volatile("movl %%gs:0x30, %0" : "=r"(Guard));
#endif
  return Guard;
}

// The guard of the segment that sweep runs its function on.
static char *SweepGuard;

// Returns the end of the caller's stack in a variadic function without fixed
// arguments on the stack. Args is its va_list after va_start.
#ifdef __aarch64__
// The saved frame pointer can be anywhere in the frame.
#define CALLER_SP(Args) ((char *)(Args).__stack)
#else
// Skip the saved frame pointer and the return address.
#define CALLER_SP(Args)                                                        \
  ((char *)__builtin_frame_address(0) + 2 * sizeof(void *))
#endif

#ifdef __aarch64__
// Larger structures are passed by reference. The first two go into registers.
typedef struct {
  long double A[4];
} StackArg;
#endif
#define TIMES4(...) __VA_ARGS__, __VA_ARGS__, __VA_ARGS__, __VA_ARGS__
#define TIMES16(...) TIMES4(TIMES4(__VA_ARGS__))

// Checks that the caller's stack, including the arguments of this call, does
// not go below the guard. The caller needs a frame of at least 256 bytes,
// because the entry check of x86 lets smaller frames go up to 256 bytes below
// it.
#define CHECK_STACK() checkStack(__LINE__)
UNUSED NOSPLIT static void checkStack(int Line, ...) {
  va_list Args;
  va_start(Args, Line);
  char *CallerSP = CALLER_SP(Args);
  va_end(Args);
  char *Guard = getGuard();
  long Overrun = Guard - CallerSP;
  // A new segment can be smaller than the function asked for, by the header of
  // the segment and the return address that __morestack pushes.
  if (Overrun > (Guard == SweepGuard ? 0 : 64))
    addError(Line);
  if (Overrun > MaxOverrun)
    MaxOverrun = Overrun;
}

// Calls Fn with the stack pointer Room bytes above the guard. The caller's
// stack pointer has to be above that.
NOSPLIT static void callAt(void (*Fn)(void), long Room) {
  char *SP = (char *)((unsigned long)(getGuard() + Room) & ~15UL);
#if defined(__aarch64__)
  __asm__ volatile("mov x19, sp\n\t"
                   "mov sp, %0\n\t"
                   "blr %1\n\t"
                   "mov sp, x19"
                   :
                   : "r"(SP), "r"(Fn)
                   : "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9",
                     "x10", "x11", "x12", "x13", "x14", "x15", "x16", "x17",
                     "x18", "x19", "x30", "v0", "v1", "v2", "v3", "v4", "v5",
                     "v6", "v7", "v16", "v17", "v18", "v19", "v20", "v21",
                     "v22", "v23", "v24", "v25", "v26", "v27", "v28", "v29",
                     "v30", "v31", "cc", "memory");
#elif defined(__x86_64__)
  __asm__ volatile("movq %%rsp, %%rbx\n\t"
                   "movq %0, %%rsp\n\t"
                   "callq *%1\n\t"
                   "movq %%rbx, %%rsp"
                   :
                   : "r"(SP), "r"(Fn)
                   : "rax", "rbx", "rcx", "rdx", "rsi", "rdi", "r8", "r9",
                     "r10", "r11", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4",
                     "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11",
                     "xmm12", "xmm13", "xmm14", "xmm15", "cc", "memory");
#else
  __asm__ volatile("movl %%esp, %%esi\n\t"
                   "movl %0, %%esp\n\t"
                   "calll *%1\n\t"
                   "movl %%esi, %%esp"
                   :
                   : "r"(SP), "r"(Fn)
                   : "eax", "ecx", "edx", "esi", "cc", "memory");
#endif
}

enum { SegmentSize = 256 * 1024 };

NOINLINE static void allocateSegment(void) {
  char Buf[SegmentSize];
  escape(Buf);
}

static void (*volatile SweepFn)(void);
static volatile long SweepMaxRoom;

NOINLINE static void sweepSegment(void) {
  SweepGuard = getGuard();
  for (long Room = SweepMaxRoom; Room >= -128; Room -= 16)
    callAt(SweepFn, Room);
}

// Calls Fn at every distance from the guard, from MaxRoom bytes above it to
// just below it. Fn needs more stack at the lower end and no more stack at the
// upper end if MaxRoom is larger than its frame.
UNUSED static void sweep(void (*Fn)(void), long MaxRoom) {
  SweepFn = Fn;
  SweepMaxRoom = MaxRoom;
  // This segment stays allocated, and sweepSegment runs on it. The end of the
  // initial stack is not protected, so an overrun would go unnoticed there.
  callAt(allocateSegment, 0);
  callAt(sweepSegment, -16);
}

UNUSED static int report(void) {
  if (NumErrors)
    printf("%d errors, the first in line %d, stack overrun %ld bytes\n",
           NumErrors, FirstErrorLine, MaxOverrun);
  return NumErrors != 0;
}

#endif // SPLIT_STACK_H
