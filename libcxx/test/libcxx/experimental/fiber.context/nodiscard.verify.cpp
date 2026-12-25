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

// Check that functions are marked [[nodiscard]]

#include <experimental/fiber_context>

void test(const std::experimental::fiber_context& f) {
  f.can_resume(); // expected-warning {{ignoring return value of function declared with 'nodiscard' attribute}}
  f.empty();      // expected-warning {{ignoring return value of function declared with 'nodiscard' attribute}}
}
