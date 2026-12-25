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

// void swap(fiber_context& other) noexcept;
// friend void swap(fiber_context& lhs, fiber_context& rhs) noexcept;

#include <cassert>
#include <experimental/fiber_context>
#include <utility>

using std::experimental::fiber_context;

template <class Swap>
void test(Swap swap_them) {
  int value = 0;
  auto set  = [&value](int v) {
    return [&value, v](fiber_context&& f) {
      value = v;
      return std::move(f);
    };
  };
  fiber_context f1(set(1)), f2(set(2)), empty;

  swap_them(f1, f2);
  assert(!f1.empty() && !f2.empty());
  assert(std::move(f1).resume().empty() && value == 2);

  swap_them(f2, empty);
  assert(f2.empty() && !empty.empty());
  assert(std::move(empty).resume().empty() && value == 1);

  swap_them(f2, empty);
  assert(f2.empty() && empty.empty());
}

int main(int, char**) {
  test([](fiber_context& lhs, fiber_context& rhs) { lhs.swap(rhs); });
  test([](fiber_context& lhs, fiber_context& rhs) { swap(lhs, rhs); });
  test([](fiber_context& lhs, fiber_context& rhs) { std::swap(lhs, rhs); });

  // Swap with itself
  fiber_context f([](fiber_context&& caller) { return std::move(caller); });
  f.swap(f);
  assert(!f.empty());
  f = std::move(f).resume();

  return 0;
}
