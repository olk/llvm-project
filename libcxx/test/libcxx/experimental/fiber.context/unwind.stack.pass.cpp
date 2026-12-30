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
// REQUIRES: has-libcxxabi
// XFAIL: availability-fiber-unwind-missing

// <experimental/fiber_context>

// void unwind(fiber_context&& f); // extension

// Unwind many frames, and unwind a fiber on the smallest stack that the constructor accepts.

#include <cassert>
#include <cstddef>
#include <cstring>
#include <experimental/fiber_context>
#include <span>
#include <stdexcept>
#include <utility>

using std::experimental::fiber_context;

int depth        = 0;
int num_handlers = 0;

struct Level {
  int number;
  char buffer[1024];
  explicit Level(int n) : number(n) {
    assert(++depth == n);
    std::memset(buffer, n, sizeof(buffer));
  }
  ~Level() {
    for (char c : buffer)
      assert(c == static_cast<char>(number));
    assert(depth-- == number);
  }
};

[[gnu::noinline]] void recurse(fiber_context& caller, int number) {
  Level level(number);
  if (number == 33) {
    caller = std::move(caller).resume();
    assert(false); // unreachable
  } else if (number % 8 != 0) {
    recurse(caller, number + 1);
  } else {
    try {
      recurse(caller, number + 1);
    } catch (...) {
      ++num_handlers;
      if (number % 16 != 0)
        throw;
    }
  }
}

alignas(16) std::byte memory[64 * 1024];

// Returns false if the stack is too small.
bool test_small_stack(std::size_t size) {
  num_handlers = 0;
  int count    = 0;
  try {
    fiber_context f(
        [&](fiber_context&& caller) {
          try {
            caller = std::move(caller).resume();
          } catch (...) {
            ++num_handlers;
          }
          assert(false); // unreachable
          return std::move(caller);
        },
        std::span(memory).last(size),
        [&](std::span<std::byte>) { ++count; });
    f = std::move(f).resume();
    unwind(std::move(f));
    assert(f.empty());
  } catch (const std::length_error&) {
    return false;
  }
  assert(num_handlers == 1 && count == 1);
  return true;
}

int main(int, char**) {
  for (int i = 0; i != 64; ++i) {
    num_handlers = 0;
    fiber_context f([](fiber_context&& caller) {
      recurse(caller, 1);
      return std::move(caller);
    });
    f = std::move(f).resume();
    assert(depth == 33);
    unwind(std::move(f));
    assert(f.empty() && depth == 0 && num_handlers == 4);
  }

  // Everything below the stack has to keep its value.
  std::memset(memory, 1, sizeof(memory));
  std::size_t size = 0;
  while (!test_small_stack(size))
    size += 16;
  for (std::byte b : std::span(memory).first(sizeof(memory) - size))
    assert(b == std::byte(1));

  return 0;
}
