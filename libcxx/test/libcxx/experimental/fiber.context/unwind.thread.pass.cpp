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
// XFAIL: availability-fiber-unwind-missing

// UNSUPPORTED: no-threads

// <experimental/fiber_context>

// void unwind(fiber_context&& f); // extension

// Any thread can unwind a fiber that has not started. Afterwards only the thread that has started it can.

#include <cassert>
#include <experimental/fiber_context>
#include <utility>

#include "make_test_thread.h"

using std::experimental::fiber_context;

struct Flag {
  bool& flag;
  ~Flag() { flag = true; }
};

int main(int, char**) {
  bool started   = false;
  bool destroyed = false;
  auto entry     = [&](fiber_context&& caller) {
    started = true;
    Flag flag{destroyed};
    caller = std::move(caller).resume();
    assert(false); // unreachable
    return std::move(caller);
  };
  fiber_context f(entry), g(entry);
  support::make_test_thread([&] {
    unwind(std::move(f));
    assert(f.empty() && !started);

    g = std::move(g).resume();
    assert(started && !destroyed);
    unwind(std::move(g));
    assert(g.empty() && destroyed);
  }).join();

  return 0;
}
