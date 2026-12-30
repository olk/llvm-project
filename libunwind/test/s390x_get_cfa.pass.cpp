// -*- C++ -*-
//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: target={{s390x-.*}}
// ADDITIONAL_COMPILE_FLAGS: -D_LIBUNWIND_IS_NATIVE_ONLY

// The CFA of a frame is 160 bytes above its stack pointer on s390x: the ABI
// register save area lies between them.

#undef NDEBUG
#include <assert.h>
#include <stdint.h>
#include <unwind.h>

static uintptr_t stack_pointer;

static _Unwind_Reason_Code check(struct _Unwind_Context *context, void *) {
  assert(_Unwind_GetCFA(context) == stack_pointer + 160);
  return _URC_END_OF_STACK;
}

static volatile _Unwind_Reason_Code result;

__attribute__((noinline)) static void trace() {
  __asm__ volatile("lgr %0, 15" : "=d"(stack_pointer));
  result = _Unwind_Backtrace(check, nullptr);
}

int main(int, char **) {
  trace();
  assert(result == _URC_END_OF_STACK);
  return 0;
}
