//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context

// ADDITIONAL_COMPILE_FLAGS: -ffiber-stack-size=4194304

// <experimental/fiber_context>

// -ffiber-stack-size sets the size of the stacks that the library allocates. The entry function does not reduce it.

#include <cassert>
#include <cstddef>
#include <cstring>
#include <experimental/fiber_context>
#include <utility>

using std::experimental::fiber_context;

template <std::size_t Size>
struct Entry {
  char data[Size] = {};
  bool* ok;
  explicit Entry(bool& b) : ok(&b) {}

  fiber_context operator()(fiber_context&& f) const {
    // Leave some space for this function and for its callers.
    char large[4 * 1024 * 1024 - 8 * 1024];
    std::memset(large, 1, sizeof(large));
    asm volatile("" : : "r"(large) : "memory");
    *ok = large[0] == 1 && data[Size - 1] == 0;
    return std::move(f);
  }
};

template <std::size_t Size>
void test() {
  bool ok = false;
  fiber_context f{Entry<Size>(ok)};
  f = std::move(f).resume();
  assert(f.empty() && ok);
}

int main(int, char**) {
  test<1>();
  test<10000>();
  test<100000>();

  return 0;
}
