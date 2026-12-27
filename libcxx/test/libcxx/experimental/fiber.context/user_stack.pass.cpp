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

// <experimental/fiber_context>

// The stack that a program passes to the constructor does not need an alignment, but a minimum size, so that the C++
// runtime can handle an exception. If the constructor throws, it has not touched the deleter.

#include <cassert>
#include <cstddef>
#include <experimental/fiber_context>
#include <span>
#include <stdexcept>
#include <utility>

#include "fiber_stack.h"

using std::experimental::fiber_context;
using Stack = std::span<std::byte>;

const Stack memory = support::allocate_fiber_stack(64 * 1024);

// Unwinds a few frames.
[[gnu::noinline]] void throw_int(int depth) {
  struct Cleanup {
    volatile int& ref;
    ~Cleanup() { ref = 0; }
  };
  volatile int local = depth;
  Cleanup cleanup{local};
  if (depth == 0)
    throw 42;
  throw_int(depth - 1);
}

bool use_stack(Stack stack) {
  int result = 0;
  int count  = 0;
  try {
    fiber_context f(
        [&](fiber_context&& caller) {
          try {
            throw_int(3);
          } catch (int value) {
            result = value;
          }
          return std::move(caller);
        },
        stack,
        [&](Stack s) {
          assert(s.data() == stack.data() && s.size() == stack.size());
          ++count;
        });
    f = std::move(f).resume();
    assert(f.empty());
  } catch (const std::length_error&) {
    assert(result == 0 && count == 0);
    return false;
  }
  assert(result == 42 && count == 1);
  return true;
}

struct Deleter {
  bool& moved_from;
  explicit Deleter(bool& m) : moved_from(m) {}
  Deleter(Deleter&& other) : moved_from(other.moved_from) { moved_from = true; }
  void operator()(Stack) const { assert(false); }
};

struct ThrowingCopy {
  ThrowingCopy() = default;
  ThrowingCopy(const ThrowingCopy&) { throw 42; }
  fiber_context operator()(fiber_context&& f) const { return std::move(f); }
};

int main(int, char**) {
  // The smallest stack that the constructor accepts is large enough.
  std::size_t size = 0;
  while (!use_stack(memory.last(size)))
    size += 16;
  assert(size > 4 * 1024 && size < 32 * 1024);
  assert(!use_stack(memory.last(size - 16)));

  // Any address and any size
  for (std::size_t offset = 0; offset != 64; ++offset) {
    assert(use_stack(memory.subspan(offset, size + 256)));
    assert(use_stack(memory.subspan(64, size + 256 + offset)));
  }

  bool moved_from = false;
  Deleter deleter(moved_from);
  const ThrowingCopy entry;
  try {
    fiber_context f(entry, memory, std::move(deleter));
    assert(false);
  } catch (int) {
  }
  assert(!moved_from);
  try {
    fiber_context f(entry, memory.first(100), std::move(deleter));
    assert(false);
  } catch (const std::length_error&) {
  }
  assert(!moved_from);

  return 0;
}
