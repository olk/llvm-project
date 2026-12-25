//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context
// REQUIRES: msan

// Pass this information for all arguments, instead of reporting them before the call.
// ADDITIONAL_COMPILE_FLAGS: -fno-sanitize-memory-param-retval

// <experimental/fiber_context>

// MemorySanitizer passes the information which arguments are initialized in memory. A switch between fibers looks like a
// call to the fiber that is resumed, but does not set this memory.

#include <cassert>
#include <experimental/fiber_context>
#include <sanitizer/msan_interface.h>
#include <utility>

using std::experimental::fiber_context;

volatile int sink;

[[gnu::noinline, clang::no_sanitize("memory")]] void ignore(long a, long b, long c, long d) {
  sink = static_cast<int>(a + b + c + d);
}

// Leaves the information that arguments are not initialized.
[[gnu::noinline]] void pass_uninitialized() {
  long value = 0;
  __msan_allocated_memory(&value, sizeof(value));
  ignore(value, value, value, value);
}

int main(int, char**) {
  int value        = 0;
  const auto entry = [&](fiber_context&& caller) {
    value *= 2;
    pass_uninitialized();
    caller = std::move(caller).resume();
    value *= 3;
    pass_uninitialized();
    return std::move(caller);
  };
  fiber_context f(entry), g(entry);

  value = 1;
  pass_uninitialized();
  f = std::move(f).resume();
  assert(!f.empty() && value == 2);

  // The first switch in a thread also calls other functions.
  value = 10;
  pass_uninitialized();
  g = std::move(g).resume();
  assert(!g.empty() && value == 20);

  value = 1;
  pass_uninitialized();
  f = std::move(f).resume();
  assert(f.empty() && value == 3);

  value = 10;
  pass_uninitialized();
  g = std::move(g).resume();
  assert(g.empty() && value == 30);

  return 0;
}
