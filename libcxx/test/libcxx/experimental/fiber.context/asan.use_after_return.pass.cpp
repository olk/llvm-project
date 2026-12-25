//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context
// REQUIRES: asan

// ADDITIONAL_COMPILE_FLAGS: -fsanitize-address-use-after-return=always

// <experimental/fiber_context>

// To find uses of variables after the function has returned, AddressSanitizer stores the variables on another stack. Each
// fiber needs one of its own, which exists until the fiber ends.

#include <cassert>
#include <experimental/fiber_context>
#include <sanitizer/asan_interface.h>
#include <utility>

using std::experimental::fiber_context;

volatile char* volatile escaped;

[[gnu::noinline]] void fill(volatile char* buffer, char value) {
  escaped = buffer;
  for (int i = 0; i < 64; ++i)
    buffer[i] = value;
}

[[gnu::noinline]] bool is_filled(const volatile char* buffer, char value) {
  for (int i = 0; i < 64; ++i)
    if (buffer[i] != value)
      return false;
  return true;
}

[[gnu::noinline]] volatile char* use_stack(int depth) {
  volatile char buffer[64];
  fill(buffer, 'x');
  if (depth > 0)
    use_stack(depth - 1);
  assert(is_filled(buffer, 'x'));
  volatile char* volatile result = buffer;
  return result;
}

int main(int, char**) {
  volatile char buffer[64];
  fill(buffer, 'm');

  void* stacks[2] = {};
  auto entry      = [&](int i) {
    return fiber_context([&, i](fiber_context&& caller) {
      volatile char local[64];
      const char value = static_cast<char>('0' + i);
      fill(local, value);
      stacks[i] = __asan_get_current_fake_stack();
      for (int j = 0; j < 3; ++j) {
        assert(__asan_address_is_poisoned(use_stack(10)));
        caller = std::move(caller).resume();
        assert(is_filled(local, value));
        assert(__asan_get_current_fake_stack() == stacks[i]);
      }
      return std::move(caller);
    });
  };
  use_stack(0);
  void* const stack = __asan_get_current_fake_stack();
  fiber_context f = entry(0), g = entry(1);
  for (int j = 0; j < 4; ++j) {
    f = std::move(f).resume();
    assert(__asan_get_current_fake_stack() == stack);
    assert(__asan_address_is_poisoned(use_stack(10)));
    g = std::move(g).resume();
    assert(is_filled(buffer, 'm'));
  }
  assert(f.empty() && g.empty());
  assert(stack != stacks[0] && stack != stacks[1] && stacks[0] != stacks[1]);

  return 0;
}
