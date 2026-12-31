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

// Test exceptions and forced unwinding in a program that runs with a guarded
// control stack (GCS). The unwinder has to remove the return addresses of the
// functions that it leaves. It cannot return to a landing pad, because GCS does
// not contain its address, and like in programs that use glibc, the kernel does
// not permit to push it (PR_SHADOW_STACK_PUSH).

// Note: This test requires GCS and a libunwind that is built with
// LIBUNWIND_ENABLE_GCS (and is setup to pass without them).

#undef NDEBUG
#include <assert.h>
#include <stdlib.h>
#include <sys/syscall.h>
#include <unwind.h>

#if defined(__ARM_FEATURE_GCS_DEFAULT)

// Enables GCS like glibc. The new stack is empty, so that the running functions
// cannot return any more. Therefore this has to be inlined.
__attribute__((always_inline)) static inline bool enable_gcs() {
  register long number asm("x8") = SYS_prctl;
  register long result asm("x0") = 75; // PR_SET_SHADOW_STACK_STATUS
  register long flags asm("x1") = 1;   // PR_SHADOW_STACK_ENABLE
  register long arg3 asm("x2") = 0;
  register long arg4 asm("x3") = 0;
  register long arg5 asm("x4") = 0;
  asm volatile("svc #0"
               : "+r"(result)
               : "r"(number), "r"(flags), "r"(arg3), "r"(arg4), "r"(arg5)
               : "memory");
  return result == 0;
}

__attribute__((always_inline)) static inline unsigned long gcs_pointer() {
  unsigned long result;
  asm volatile("mrs %0, s3_3_c2_c5_1" : "=r"(result)); // GCSPR_EL0
  return result;
}

static int objects = 0;

// The same function calls the constructor and, in a landing pad, the
// destructor. GCS has to contain the same number of addresses in both cases.
struct Object {
  unsigned long pointer;
  __attribute__((noinline)) Object() : pointer(gcs_pointer()) { ++objects; }
  __attribute__((noinline)) ~Object() {
    assert(gcs_pointer() == pointer);
    --objects;
  }
};

__attribute__((noinline)) static void nested(int depth, void (*function)()) {
  Object object;
  if (depth == 0)
    function();
  else
    nested(depth - 1, function);
}

static void throw_exception() { throw 1; }

__attribute__((noinline)) static bool catch_exception() {
  try {
    try {
      nested(10, throw_exception);
    } catch (...) {
      throw;
    }
  } catch (int) {
    return objects == 0;
  }
  return false;
}

static _Unwind_Reason_Code stop(int, _Unwind_Action actions,
                                _Unwind_Exception_Class, _Unwind_Exception *,
                                struct _Unwind_Context *, void *) {
  assert((actions & _UA_END_OF_STACK) == 0);
  if (objects == 0)
    _Exit(0);
  return _URC_NO_REASON;
}

static _Unwind_Exception forced;
static void unwind() { _Unwind_ForcedUnwind(&forced, stop, nullptr); }

int main(int, char **) {
  if (!enable_gcs())
    return 0;
  assert(gcs_pointer() != 0);
  for (int i = 0; i < 3; ++i)
    assert(catch_exception());
  nested(10, unwind);
  abort(); // The function stop() ends the program.
}

#else
int main(int, char **) { return 0; }
#endif
