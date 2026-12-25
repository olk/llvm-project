//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context

// <experimental/fiber_context>

// fiber_context(fiber_context&& other) noexcept;

#include <cassert>
#include <experimental/fiber_context>
#include <utility>

using std::experimental::fiber_context;

int main(int, char**) {
  {
    fiber_context empty;
    fiber_context f(std::move(empty));
    assert(f.empty() && empty.empty());
  }
  {
    // The new object represents the same fiber, before and after it has started.
    int step = 0;
    fiber_context f1([&](fiber_context&& f) {
      step = 1;
      f    = std::move(f).resume();
      step = 2;
      return std::move(f);
    });
    fiber_context f2(std::move(f1));
    assert(f1.empty() && !f2.empty() && step == 0);

    f2 = std::move(f2).resume();
    assert(!f2.empty() && step == 1);

    fiber_context f3 = std::move(f2);
    assert(f2.empty() && !f3.empty());
    assert(std::move(f3).resume().empty() && step == 2);
    assert(f3.empty());
  }

  return 0;
}
