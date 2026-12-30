// -*- C++ -*-
//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: target={{powerpc64(le)?-.*linux.*}}

// A floating-point register is the upper half of a vector register. On
// little-endian systems, this half has the higher address in the context.

#undef NDEBUG
#include <assert.h>
#include <libunwind.h>

__attribute__((noinline)) static void change_and_resume_caller() {
  // The prologue saves the registers that this statement changes.
  __asm__ volatile("fmr 14, %0\n\tfmr 31, %0" : : "d"(1.0) : "fr14", "fr31");
  unw_context_t context;
  unw_cursor_t cursor;
  assert(unw_getcontext(&context) == UNW_ESUCCESS);
  assert(unw_init_local(&cursor, &context) == UNW_ESUCCESS);

  unw_fpreg_t f14, f31;
  assert(unw_get_fpreg(&cursor, UNW_PPC64_F14, &f14) == UNW_ESUCCESS);
  assert(unw_get_fpreg(&cursor, UNW_PPC64_F31, &f31) == UNW_ESUCCESS);
  assert(f14 == 1.0);
  assert(f31 == 1.0);

  assert(unw_step(&cursor) > 0);
  unw_resume(&cursor);
}

int main(int, char **) {
  double f14, f31;
  __asm__ volatile("fmr 14, %0\n\tfmr 31, %1"
                   :
                   : "d"(2.0), "d"(3.0)
                   : "fr14", "fr31");
  // An indirect call, because unw_step only restores the TOC pointer if the
  // caller does it, too.
  void (*volatile function)() = change_and_resume_caller;
  function();
  __asm__ volatile("fmr %0, 14\n\tfmr %1, 31"
                   : "=&d"(f14), "=d"(f31)
                   :
                   : "fr14", "fr31");
  assert(f14 == 2.0);
  assert(f31 == 3.0);
  return 0;
}
