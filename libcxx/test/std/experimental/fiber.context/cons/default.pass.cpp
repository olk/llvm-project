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

// fiber_context() noexcept;

#include <cassert>
#include <experimental/fiber_context>

int main(int, char**) {
  std::experimental::fiber_context f;
  assert(f.empty());
  assert(!f);
  assert(!f.can_resume());

  return 0;
}
