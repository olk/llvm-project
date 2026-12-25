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

// fiber_context& operator=(fiber_context&& other) noexcept;

#include <cassert>
#include <experimental/fiber_context>
#include <utility>

using std::experimental::fiber_context;

int main(int, char**) {
  {
    fiber_context f1, f2;
    assert(&(f1 = std::move(f2)) == &f1);
    assert(f1.empty() && f2.empty());
    f1 = fiber_context();
    assert(f1.empty());
  }
  {
    // An empty object can be assigned to itself.
    fiber_context f;
    fiber_context& ref = f;
    f                  = std::move(ref);
    assert(f.empty());
  }
  {
    bool called = false;
    fiber_context f1([&](fiber_context&& f) {
      called = true;
      return std::move(f);
    });
    fiber_context f2;
    assert(&(f2 = std::move(f1)) == &f2);
    assert(f1.empty() && !f2.empty() && !called);
    f1 = std::move(f2).resume();
    assert(f1.empty() && f2.empty() && called);
  }

  return 0;
}
