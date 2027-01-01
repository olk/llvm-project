//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context
// REQUIRES: has-split-stack

// ADDITIONAL_COMPILE_FLAGS: -fsplit-stack

// <experimental/fiber_context>

// With -fsplit-stack, the stack of a fiber grows. libgcc stores the stack segments and the limit of the current one for
// each thread, so that they have to be exchanged when another fiber is resumed.

#include <cassert>
#include <cstddef>
#include <experimental/fiber_context>
#include <span>
#include <utility>

#include "test_macros.h"

using std::experimental::fiber_context;

volatile char* volatile escaped;

// Uses 1 KiB of the stack for each level and calls a function at the deepest one.
template <class Function>
[[gnu::noinline]] int recurse(int depth, const Function& function) {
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

// Much more than the size of any stack in this test
const int max_depth = 4000;

void test(auto create) {
  auto entry = [](fiber_context&& caller) {
    for (int depth : {0, max_depth, 10, max_depth}) {
      const auto suspend = [&] { caller = std::move(caller).resume(); };
      assert(recurse(depth, suspend) == depth + 1);
      assert(recurse(max_depth, [] {}) == max_depth + 1);
    }
    return std::move(caller);
  };
  fiber_context f = create(0, entry), g = create(1, entry);
  // Suspend both fibers at different depths.
  f = std::move(f).resume();
  f = std::move(f).resume();
  while (!f.empty() || !g.empty()) {
    if (!f.empty())
      f = std::move(f).resume();
    if (!g.empty())
      g = std::move(g).resume();
    // The stack of the thread grows, too.
    assert(recurse(2 * max_depth, [] {}) == 2 * max_depth + 1);
  }

  // Resume a fiber when the stack of the thread has grown.
  fiber_context h = create(0, entry);
  while (!h.empty())
    recurse(2 * max_depth, [&] { h = std::move(h).resume(); });
}

alignas(16) std::byte memory[2][32 * 1024];

int main(int, char**) {
  for (int i = 0; i < 3; ++i) {
    test([](int, const auto& entry) { return fiber_context(entry); });
    test([](int n, const auto& entry) {
      return fiber_context(entry, std::span(memory[n]), [](std::span<std::byte>) {});
    });
  }

  return 0;
}
