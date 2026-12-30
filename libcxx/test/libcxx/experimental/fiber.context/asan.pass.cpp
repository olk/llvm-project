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
// REQUIRES: asan
// XFAIL: availability-fiber-unwind-missing

// Keep the variables on the stack.
// ADDITIONAL_COMPILE_FLAGS: -fsanitize-address-use-after-return=never

// <experimental/fiber_context>

// AddressSanitizer poisons memory next to local variables. If an exception leaves the function, it removes the poison from
// the stack, whose bounds it has to know.

#include <cassert>
#include <cstddef>
#include <experimental/fiber_context>
#include <sanitizer/asan_interface.h>
#include <span>
#include <utility>

using std::experimental::fiber_context;

alignas(16) std::byte memory[256 * 1024];

// The part of the stack that has been used by functions that do not run any more
bool is_clean(const void* frame) {
  const std::size_t size = 4096;
  return __asan_region_is_poisoned(static_cast<char*>(const_cast<void*>(frame)) - size, size) == nullptr;
}

struct Check {
  int& result;
  [[gnu::noinline, clang::no_sanitize("address")]] ~Check() {
    // This function does not have a redzone itself.
    result += is_clean(__builtin_frame_address(0)) ? 1 : 100;
  }
};

// The compiler does not know any more who uses the variable, so that it cannot leave out the redzones.
volatile char* volatile escaped;
[[gnu::noinline]] void use(volatile char* buffer) {
  escaped   = buffer;
  buffer[0] = 1;
}

[[gnu::noinline]] void poison(int depth, fiber_context* caller = nullptr) {
  volatile char buffer[64];
  use(buffer);
  assert(__asan_region_is_poisoned(const_cast<char*>(buffer), sizeof(buffer) + 1) != nullptr);
  if (depth > 0)
    poison(depth - 1, caller);
  else if (caller != nullptr)
    *caller = std::move(*caller).resume();
  else
    throw 1;
  use(buffer);
}

// There is poison on the stack at the end of the handler, because the variable does not exist any more.
[[gnu::noinline]] void handler(fiber_context& caller) {
  try {
    poison(5, &caller);
  } catch (...) {
    volatile char buffer[64];
    use(buffer);
  }
}

void test(std::span<std::byte> stack) {
  int result = 0;
  auto entry = [&](fiber_context&& caller) {
    {
      Check check{result};
      try {
        poison(5);
      } catch (int) {
      }
    }
    assert(result == 1);
    Check outer{result};
    Check inner{result};
    handler(caller);
    return std::move(caller);
  };
  auto deleter = [&](std::span<std::byte> s) {
    assert(__asan_region_is_poisoned(s.data(), s.size()) == nullptr);
    result += 10;
  };

  // The fiber ends while there is poison on the stack.
  fiber_context f(entry, stack, deleter);
  f = std::move(f).resume();
  assert(!f.empty() && result == 1);
  f = std::move(f).resume();
  assert(f.empty() && result == 13);

  // The fiber is unwound. The handler does not throw an exception when it ends.
  result = 0;
  fiber_context g(entry, stack, deleter);
  g = std::move(g).resume();
  assert(!g.empty() && result == 1);
  unwind(std::move(g));
  assert(result == 13);

  // The same works for the stack of the thread afterwards.
  result = 0;
  {
    Check check{result};
    try {
      poison(5);
    } catch (int) {
    }
  }
  assert(result == 1);
}

int main(int, char**) {
  test(memory);
  // A stack on the heap has a redzone on both sides.
  std::byte* const heap = new std::byte[64 * 1024];
  test(std::span(heap, 64 * 1024));
  assert(__asan_address_is_poisoned(heap - 1) && __asan_address_is_poisoned(heap + 64 * 1024));
  delete[] heap;

  return 0;
}
