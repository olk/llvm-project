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

// bool empty() const noexcept;
// explicit operator bool() const noexcept;

#include <cassert>
#include <experimental/fiber_context>
#include <utility>

using std::experimental::fiber_context;

void test(const fiber_context& f, bool empty) {
  assert(f.empty() == empty);
  assert(static_cast<bool>(f) == !empty);
}

int main(int, char**) {
  fiber_context f;
  test(f, true);

  // A fiber that has not started, a suspended one, and one that has ended
  f = fiber_context([&](fiber_context&& caller) {
    // No object represents the running fiber.
    test(f, true);
    test(caller, false);
    fiber_context next = std::move(caller).resume();
    test(caller, true);
    test(next, false);
    return next;
  });
  test(f, false);
  f = std::move(f).resume();
  test(f, false);
  f = std::move(f).resume();
  test(f, true);

  return 0;
}
