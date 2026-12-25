//===-- fiber-switch.h - Helpers for the fiber tests ------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef FIBER_SWITCH_H
#define FIBER_SWITCH_H

#include <stdio.h>
#include <stdlib.h>

#define NOINLINE __attribute__((noinline))

// The attributes of the first function of a fiber.
#ifdef __i386__
#define ENTRY __attribute__((fastcall))
#else
#define ENTRY
#endif

typedef void *State[6];
typedef void (*Entry)(void *, void *);

#define STACK(Name) __attribute__((aligned(16))) static char Name[256 * 1024]

#define CHECK(Cond) ((Cond) ? (void)0 : fail(__LINE__))

NOINLINE static void fail(int Line) {
  printf("check in line %d failed\n", Line);
  fflush(stdout);
  _Exit(1);
}

// Keeps the memory that P points to, and everything stored in it, alive. This is
// not inlined, because the compiler always checks for clobbers of the base
// pointer in functions that contain inline assembly.
NOINLINE __attribute__((unused)) static void escape(void *P) {
  __asm__ volatile("" : : "r"(P) : "memory");
}

// Returns a value that the compiler does not know.
NOINLINE __attribute__((unused)) static int hide(int X) {
  __asm__ volatile("" : "+r"(X));
  return X;
}

#endif // FIBER_SWITCH_H
