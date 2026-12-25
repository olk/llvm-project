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

// A fiber uses the variables with thread storage duration of the thread that runs it.

#include <cassert>
#include <experimental/fiber_context>
#include <utility>

#include "make_test_thread.h"

using std::experimental::fiber_context;

thread_local int counter = 0;

int main(int, char**) {
  fiber_context f([](fiber_context&& caller) {
    assert(counter == 11);
    ++counter;
    caller = std::move(caller).resume();
    assert(counter == 22);
    ++counter;
    return std::move(caller);
  });
  support::make_test_thread([&] {
    counter = 10;
    f       = std::move(f).resume_with([](fiber_context&& caller) {
      ++counter;
      return std::move(caller);
    });
    assert(counter == 12);
    counter += 10;
    f = std::move(f).resume();
    assert(f.empty() && counter == 23);
  }).join();
  assert(counter == 0);

  return 0;
}
