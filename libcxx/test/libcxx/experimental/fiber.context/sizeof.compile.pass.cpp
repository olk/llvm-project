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

// A fiber_context only refers to the state of the fiber, which is on the stack of the fiber.

#include <experimental/fiber_context>

static_assert(sizeof(std::experimental::fiber_context) == sizeof(void*));
static_assert(alignof(std::experimental::fiber_context) == alignof(void*));
