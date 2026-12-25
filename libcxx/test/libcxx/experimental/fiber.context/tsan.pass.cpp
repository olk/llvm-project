//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context
// REQUIRES: tsan

// <experimental/fiber_context>

// ThreadSanitizer keeps a call stack for each fiber.

#include <cassert>
#include <experimental/fiber_context>
#include <sanitizer/tsan_interface.h>
#include <utility>

using std::experimental::fiber_context;

int main(int, char**) {
  void* const thread = __tsan_get_current_fiber();
  void* fiber        = nullptr;
  auto entry         = [&](fiber_context&& caller) {
    fiber = __tsan_get_current_fiber();
    assert(fiber != thread);
    caller = std::move(caller).resume();
    assert(__tsan_get_current_fiber() == fiber);
    // The function is a part of the fiber that calls resume_with.
    caller = std::move(caller).resume_with([&](fiber_context&& f) {
      assert(__tsan_get_current_fiber() == thread);
      return std::move(f);
    });
    return std::move(caller);
  };
  fiber_context f(entry);
  f = std::move(f).resume();
  assert(__tsan_get_current_fiber() == thread);
  f = std::move(f).resume();
  assert(__tsan_get_current_fiber() == thread);
  f = std::move(f).resume();
  assert(f.empty() && __tsan_get_current_fiber() == thread);

  return 0;
}
