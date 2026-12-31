// -*- C++ -*-
//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: target={{aarch64-(.+-)?linux.*}}
// UNSUPPORTED: no-exceptions

// Test that libunwind disables ZA (and commits a lazy save of ZA) before it
// enters a landing pad. aarch64_za_unwind.pass.cpp tests the same for
// unw_resume. libunwind uses different code for landing pads and unw_resume if
// it is built with LIBUNWIND_ENABLE_GCS.

// Note: This test requires SME (and is setup to pass on targets without SME).

#undef NDEBUG
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/auxv.h>
#include <unwind.h>

struct TPIDR2Block {
  void *za_save_buffer;
  uint64_t num_save_slices;
};

static bool is_za_on() {
  uint64_t svcr;
  asm volatile("mrs %0, s3_3_c4_c2_2" : "=r"(svcr)); // SVCR
  return (svcr & 0b10) != 0;
}

static TPIDR2Block *get_lazy_save() {
  TPIDR2Block *block;
  asm volatile("mrs %0, s3_3_c13_c0_5" : "=r"(block)); // TPIDR2_EL0
  return block;
}

static int cleanups = 0;

struct Cleanup {
  ~Cleanup() {
    assert(!is_za_on());
    assert(get_lazy_save() == nullptr);
    ++cleanups;
  }
};

// The destructor only runs in a landing pad.
__attribute__((noinline)) static void private_za(void (*function)()) {
  Cleanup cleanup;
  function();
  abort();
}

__attribute__((noinline)) static void
za_function_with_lazy_save(void (*function)()) {
  static uint8_t buffer[256 * 256];
  memset(buffer, 0xAA, sizeof(buffer));

  // Zero and enable ZA. It has as many rows as a row has bytes.
  register uint64_t vector_length asm("x8");
  asm volatile(".inst 0xd503457f\n\t" // smstart za
               ".inst 0x04bf5828"     // rdsvl x8, #1
               : "=r"(vector_length));
  const uint64_t size = vector_length;
  TPIDR2Block block = {buffer, size};
  asm volatile("msr s3_3_c13_c0_5, %0" : : "r"(&block) : "memory");
  assert(is_za_on());

  cleanups = 0;
  try {
    private_za(function);
  } catch (int) {
  }

  assert(cleanups == 1);
  assert(!is_za_on());
  assert(get_lazy_save() == nullptr);
  for (uint64_t i = 0; i < size * size; ++i)
    assert(buffer[i] == 0);
}

static void throw_exception() { throw 1; }

static _Unwind_Reason_Code stop(int, _Unwind_Action actions,
                                _Unwind_Exception_Class, _Unwind_Exception *,
                                struct _Unwind_Context *, void *) {
  assert((actions & _UA_END_OF_STACK) == 0);
  if (cleanups == 1)
    _Exit(0);
  return _URC_NO_REASON;
}

static _Unwind_Exception forced;
static void unwind() { _Unwind_ForcedUnwind(&forced, stop, nullptr); }

int main(int, char **) {
  if ((getauxval(AT_HWCAP2) & (1 << 23)) == 0) // HWCAP2_SME
    return 0;
  za_function_with_lazy_save(throw_exception);
  za_function_with_lazy_save(unwind);
  abort(); // The function stop() ends the program.
}
