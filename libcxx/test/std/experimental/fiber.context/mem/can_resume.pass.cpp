//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context

// UNSUPPORTED: no-threads

// <experimental/fiber_context>

// bool can_resume() const noexcept;

#include <cassert>
#include <experimental/fiber_context>
#include <thread>
#include <utility>

#include "make_test_thread.h"

using std::experimental::fiber_context;

template <class Function>
void run_in_thread(Function f) {
  support::make_test_thread(f).join();
}

fiber_context suspend_once(fiber_context&& caller) {
  assert(caller.can_resume());
  caller = std::move(caller).resume();
  assert(caller.can_resume());
  return std::move(caller);
}

void test_owner(fiber_context& f) {
  assert(f.can_resume());
  run_in_thread([&] { assert(!f.can_resume()); });
}

int main(int, char**) {
  assert(!fiber_context().can_resume());

  // Any thread can start a fiber.
  fiber_context f(suspend_once);
  assert(f.can_resume());
  run_in_thread([&] { assert(f.can_resume()); });

  // From then on, it belongs to this thread.
  f = std::move(f).resume();
  test_owner(f);
  f = std::move(f).resume();
  assert(!f.can_resume());

  // Another thread is the owner.
  f = fiber_context(suspend_once);
  run_in_thread([&] {
    f = std::move(f).resume();
    test_owner(f);
    f = std::move(f).resume();
    assert(f.empty());
  });

  // The default fiber of a thread belongs to that thread.
  run_in_thread([&] {
    fiber_context g([&](fiber_context&& caller) {
      test_owner(caller);
      return std::move(caller);
    });
    g = std::move(g).resume();
  });

  return 0;
}
