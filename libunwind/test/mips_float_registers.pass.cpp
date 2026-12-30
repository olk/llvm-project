// -*- C++ -*-
//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: target={{mips.*}}

// The call-saved floating-point registers of a function have to be unchanged
// when unw_resume continues in it, no matter if the function that was unwound
// has saved them or not.

#undef NDEBUG
#include <assert.h>
#include <libunwind.h>
#include <stdint.h>

#if !defined(__mips_hard_float)
#define REGISTERS(X)
#elif defined(__mips_single_float)
#if defined(_ABIO32) && _MIPS_SIM == _ABIO32
#define REGISTERS(X)                                                           \
  X(20) X(21) X(22) X(23) X(24) X(25) X(26) X(27) X(28) X(29) X(30) X(31)
#else
#define REGISTERS(X)
#endif
#elif defined(_ABI64) && _MIPS_SIM == _ABI64
#define REGISTERS(X) X(24) X(25) X(26) X(27) X(28) X(29) X(30) X(31)
#else
#define REGISTERS(X) X(20) X(22) X(24) X(26) X(28) X(30)
#endif

#if defined(__mips_single_float)
typedef uint32_t value_t;
#define SET(N) "l.s $f" #N ", 4*" #N "(%0)\n\t"
#define GET(N) "s.s $f" #N ", 4*" #N "(%0)\n\t"
#else
typedef uint64_t value_t;
#define SET(N) "l.d $f" #N ", 8*" #N "(%0)\n\t"
#define GET(N) "s.d $f" #N ", 8*" #N "(%0)\n\t"
#endif
#define NAME(N) , "$f" #N
#define CHECK(N) assert(actual[N] == expected[N]);

static value_t expected[32], other[32], actual[32];

// This is part of the function that is unwound, because the context has to
// belong to its frame.
__attribute__((always_inline)) static inline void resume_caller() {
  unw_context_t context;
  unw_cursor_t cursor;
  assert(unw_getcontext(&context) == UNW_ESUCCESS);
  assert(unw_init_local(&cursor, &context) == UNW_ESUCCESS);
  assert(unw_step(&cursor) > 0);
  unw_resume(&cursor);
}

__attribute__((noinline)) static void registers_not_saved() { resume_caller(); }

__attribute__((noinline)) static void registers_saved() {
  // The prologue saves the registers that this statement changes.
  __asm__ volatile(REGISTERS(SET) : : "r"(other) : "memory" REGISTERS(NAME));
  resume_caller();
}

__attribute__((noinline)) static void test(void (*function)()) {
  __asm__ volatile(REGISTERS(SET) : : "r"(expected) : "memory" REGISTERS(NAME));
  function();
  __asm__ volatile(REGISTERS(GET) : : "r"(actual) : "memory");
  REGISTERS(CHECK)
}

int main(int, char **) {
  for (unsigned i = 0; i != 32; ++i) {
    // The halves of a register are different.
    expected[i] = static_cast<value_t>(0x1000000020000000 +
                                       i * UINT64_C(0x0000000100000100));
    other[i] = ~expected[i];
  }
  test(registers_not_saved);
  test(registers_saved);
  return 0;
}
