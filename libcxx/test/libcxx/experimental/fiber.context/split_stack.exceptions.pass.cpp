//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context
// UNSUPPORTED: no-exceptions
// REQUIRES: has-split-stack

// ADDITIONAL_COMPILE_FLAGS: -fsplit-stack

// <experimental/fiber_context>

// With -fsplit-stack, exceptions and unwind() leave the stack segments of a fiber.

#include <cassert>
#include <cstddef>
#include <experimental/fiber_context>
#include <utility>

#include "test_macros.h"

using std::experimental::fiber_context;

volatile char* volatile escaped;
int num_objects = 0;

struct Object {
  Object() { ++num_objects; }
  ~Object() { --num_objects; }
};

// Uses 1 KiB of the stack for each level and calls a function at the deepest one.
template <class Function>
[[gnu::noinline]] int recurse(int depth, const Function& function) {
  Object object;
  volatile char buffer[1024];
  escaped    = buffer;
  buffer[0]  = static_cast<char>(depth);
  int result = 1;
  if (depth > 0)
    result += recurse(depth - 1, function);
  else
    function();
  assert(buffer[0] == static_cast<char>(depth));
  return result;
}

const int max_depth = 4000;

[[gnu::noinline]] void leave_segments(int depth) {
  const int before = num_objects;
  try {
    recurse(depth, [] { throw 1; });
    assert(false); // unreachable
  } catch (int) {
  }
  assert(num_objects == before);
}

int main(int, char**) {
  auto entry = [](fiber_context&& caller) {
    for (int depth : {0, max_depth, 10, max_depth}) {
      leave_segments(depth);
      // The stack still grows afterwards.
      assert(recurse(max_depth, [] {}) == max_depth + 1);
      const auto suspend = [&] { caller = std::move(caller).resume(); };
      assert(recurse(depth, suspend) == depth + 1);
    }
    return std::move(caller);
  };
  for (int i = 0; i < 6; ++i) {
    fiber_context f(entry), g(entry);
    for (int j = 0; j <= i && f; ++j) {
      f = std::move(f).resume();
      g = std::move(g).resume();
      leave_segments(max_depth);
      assert(recurse(2 * max_depth, [] {}) == 2 * max_depth + 1);
    }
    assert(f.empty() == (i > 3) && g.empty() == (i > 3));
    if (f) {
      assert(num_objects != 0);
      unwind(std::move(f));
      unwind(std::move(g));
    }
    assert(num_objects == 0);
    assert(recurse(2 * max_depth, [] {}) == 2 * max_depth + 1);
  }

  return 0;
}
