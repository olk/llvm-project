// -*- C++ -*-
//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: target={{powerpc64(le)?-.*linux.*}}

// A function saves the condition register in 4 bytes of its caller's frame. In
// the ELFv1 ABI, the unwind information only mentions cr2, which stands for all
// call-saved fields.

#undef NDEBUG
#include <assert.h>
#include <libunwind.h>
#include <stdint.h>

__attribute__((noinline)) static void check(uint32_t cr) {
  // The prologue saves the fields that this statement changes.
  __asm__ volatile("mtcrf 56, %0" : : "r"(~cr) : "cr2", "cr3", "cr4");
  unw_context_t context;
  unw_cursor_t cursor;
  assert(unw_getcontext(&context) == UNW_ESUCCESS);
  assert(unw_init_local(&cursor, &context) == UNW_ESUCCESS);
  assert(unw_step(&cursor) > 0);

  unw_word_t cr2, cr3, cr4;
  assert(unw_get_reg(&cursor, UNW_PPC64_CR2, &cr2) == UNW_ESUCCESS);
  assert(unw_get_reg(&cursor, UNW_PPC64_CR3, &cr3) == UNW_ESUCCESS);
  assert(unw_get_reg(&cursor, UNW_PPC64_CR4, &cr4) == UNW_ESUCCESS);
  assert(cr2 == (cr & 0x00F00000));
  assert(cr3 == (cr & 0x000F0000));
  assert(cr4 == (cr & 0x0000F000));
}

__attribute__((noinline)) static void test(uint32_t cr) {
  // The save area at 8(1) is followed by 4 unused bytes.
  __asm__ volatile("stw %0, 12(1)\n\tmtcrf 56, %1"
                   :
                   : "r"(~cr), "r"(cr)
                   : "cr2", "cr3", "cr4", "memory");
  check(cr);
  __asm__ volatile(""); // not a tail call
}

int main(int, char **) {
  test(0x00000000);
  test(0xFFFFFFFF);
  test(0x12345678);
  test(0xEDCBA987);
  return 0;
}
