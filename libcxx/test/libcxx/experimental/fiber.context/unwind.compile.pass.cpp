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

// <experimental/fiber_context>

// void unwind(fiber_context&& f); // extension

#include <concepts>
#include <experimental/fiber_context>
#include <utility>

using std::experimental::fiber_context;

template <class T>
concept can_unwind = requires(T&& f) {
  { unwind(std::forward<T>(f)) } -> std::same_as<void>;
};
static_assert(can_unwind<fiber_context>);
static_assert(!can_unwind<fiber_context&>);
static_assert(!can_unwind<const fiber_context>);

void test(fiber_context f) { std::experimental::unwind(std::move(f)); }
