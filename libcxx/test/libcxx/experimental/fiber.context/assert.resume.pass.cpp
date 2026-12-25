//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context

// REQUIRES: has-unix-headers
// REQUIRES: libcpp-hardening-mode={{extensive|debug}}
// UNSUPPORTED: no-threads
// XFAIL: libcpp-hardening-mode=debug && availability-verbose_abort-missing

// <experimental/fiber_context>

// Only a fiber that belongs to the running thread, or to none, can be resumed.

#include <experimental/fiber_context>
#include <functional>
#include <utility>

#include "check_assertion.h"
#include "make_test_thread.h"

using std::experimental::fiber_context;

int main(int, char**) {
  fiber_context f;
  TEST_LIBCPP_ASSERT_FAILURE(std::move(f).resume(), "fiber_context: cannot resume an empty fiber_context");
  TEST_LIBCPP_ASSERT_FAILURE(
      std::move(f).resume_with(std::identity()), "fiber_context: cannot resume an empty fiber_context");

  auto suspend = [](fiber_context&& caller) { return std::move(caller).resume(); };
  support::make_test_thread([&] { f = fiber_context(suspend).resume(); }).join();
  TEST_LIBCPP_ASSERT_FAILURE(
      std::move(f).resume(), "fiber_context: cannot resume a fiber that belongs to another thread");

  fiber_context main_fiber;
  fiber_context g([&](fiber_context&& caller) {
    main_fiber = std::move(caller);
    return std::move(f);
  });
  TEST_LIBCPP_ASSERT_FAILURE(
      std::move(g).resume(), "fiber_context: the entry function returned a fiber that belongs to another thread");

  // The destructors would end the program.
  std::_Exit(0);
}
