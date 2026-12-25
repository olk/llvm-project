//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context

// check_assertion.h requires Unix headers and regex support.
// REQUIRES: has-unix-headers
// UNSUPPORTED: no-localization

// <experimental/fiber_context>

// std::terminate is called when
// - a non-empty fiber_context is destroyed,
// - a non-empty fiber_context is the target of an assignment,
// - the entry function of a fiber returns an empty fiber_context,
// - the entry function of a fiber exits via an exception.

#include <cassert>
#include <exception>
#include <experimental/fiber_context>
#include <utility>

#include "check_assertion.h"
#include "test_macros.h"

using std::experimental::fiber_context;

fiber_context suspend_once(fiber_context&& f) { return std::move(f).resume(); }

// Keeps the object that represents the main fiber alive, because its destructor would also end the program.
fiber_context& kept() {
  static fiber_context* f = new fiber_context();
  return *f;
}

std::terminate_handler expected_handler;

int main(int, char**) {
  // Destructor of an object for a fiber that has not started
  EXPECT_STD_TERMINATE([] { fiber_context f(suspend_once); });

  // Destructor of an object for a suspended fiber
  EXPECT_STD_TERMINATE([] { fiber_context f = fiber_context(suspend_once).resume(); });

  // Assignment
  EXPECT_STD_TERMINATE([] {
    kept() = fiber_context(suspend_once);
    kept() = fiber_context();
  });
  EXPECT_STD_TERMINATE([] {
    kept()                   = fiber_context(suspend_once);
    fiber_context* const ptr = new fiber_context(suspend_once);
    kept()                   = std::move(*ptr);
  });
  EXPECT_STD_TERMINATE([] {
    kept()             = fiber_context(suspend_once);
    fiber_context& ref = kept();
    kept()             = std::move(ref);
  });

  // The entry function returns an empty object
  EXPECT_STD_TERMINATE([] {
    (void)fiber_context([](fiber_context&& f) {
      kept() = std::move(f);
      return fiber_context();
    }).resume();
  });

#ifndef TEST_HAS_NO_EXCEPTIONS
  // The entry function exits via an exception, which is the currently handled one then
  EXPECT_STD_TERMINATE([] {
    expected_handler = std::set_terminate([] {
      if (std::current_exception() != nullptr)
        expected_handler();
    });
    try {
      (void)fiber_context([](fiber_context&& f) -> fiber_context {
        kept() = std::move(f);
        throw 42;
      }).resume();
    } catch (...) {
      // The caller of the constructor or of resume() does not get the exception.
    }
  });
#endif

  return 0;
}
