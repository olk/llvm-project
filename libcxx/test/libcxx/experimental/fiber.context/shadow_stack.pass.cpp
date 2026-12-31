//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context
// REQUIRES: target={{(x86_64|aarch64)-(.+-)?linux.*}}

// The compile flags of this file are per target, because each architecture
// spells the option differently.
// ADDITIONAL_COMPILE_FLAGS(target=x86_64-linux-gnu): -fcf-protection=full
// ADDITIONAL_COMPILE_FLAGS(target=x86_64-unknown-linux-gnu): -fcf-protection=full
// ADDITIONAL_COMPILE_FLAGS(target=x86_64-pc-linux-gnu): -fcf-protection=full
// ADDITIONAL_COMPILE_FLAGS(target=aarch64-linux-gnu): -mbranch-protection=gcs
// ADDITIONAL_COMPILE_FLAGS(target=aarch64-unknown-linux-gnu): -mbranch-protection=gcs
// ADDITIONAL_COMPILE_FLAGS(target=aarch64-pc-linux-gnu): -mbranch-protection=gcs

// <experimental/fiber_context>

// If the program runs with a shadow stack, each fiber needs a shadow stack, too. The processor compares the address of
// each return with it. This depends on the processor, the operating system, the C library and all object files. The test
// also has to pass without a shadow stack.

#include <cassert>
#include <cstddef>
#include <experimental/fiber_context>
#include <span>
#include <utility>

#include "test_macros.h"

using std::experimental::fiber_context;

#if defined(__x86_64__)
[[gnu::noinline, gnu::target("shstk")]] unsigned long long shadow_stack_pointer() { return __builtin_ia32_rdsspq(0); }
#else
[[gnu::noinline]] unsigned long long shadow_stack_pointer() {
  // CHKFEAT clears the bit of a feature that is enabled. A processor without guarded control stacks keeps the bit set,
  // and reading the register there is an illegal instruction.
  register unsigned long features asm("x16") = 1;
  asm volatile("hint #40" : "+r"(features));
  if (features != 0)
    return 0;
  unsigned long long result;
  asm volatile("mrs %0, s3_3_c2_c5_1" : "=r"(result)); // GCSPR_EL0
  return result;
}
#endif

[[gnu::noinline]] int recurse(int depth) {
  int result = 0;
  if (depth > 0)
    result = recurse(depth - 1);
  asm volatile("" : "+r"(result)); // Not a tail call
  return result + 1;
}

// Returns the number of calls that fit on the stack above this address.
[[gnu::noinline]] int recurse_until(const char* end) {
  int result = 0;
  if (static_cast<char*>(__builtin_frame_address(0)) > end)
    result = recurse_until(end);
  asm volatile("" : "+r"(result)); // Not a tail call
  return result + 1;
}

[[gnu::noinline]] void nested_resume(fiber_context& other, int depth) {
  if (depth > 0)
    nested_resume(other, depth - 1);
  else
    other = std::move(other).resume();
  asm volatile("");
}

#ifndef TEST_HAS_NO_EXCEPTIONS
[[gnu::noinline]] int nested_throw(int depth) {
  if (depth == 0)
    throw 1;
  return nested_throw(depth - 1) + 1;
}

[[gnu::noinline]] bool catch_exception() {
  try {
    nested_throw(20);
  } catch (int) {
    return true;
  }
  return false;
}
#endif

struct Counter {
  int& counter;
  ~Counter() { counter += recurse(9); }
};

alignas(16) std::byte memory[64 * 1024];

int main(int, char**) {
  const bool active = shadow_stack_pointer() != 0;

  int counter = 0;
  auto entry  = [&](fiber_context&& caller) {
    Counter c{counter};
    const unsigned long long ssp = shadow_stack_pointer();
    assert((ssp != 0) == active);
    for (int depth = 0; depth < 5; ++depth) {
      nested_resume(caller, depth);
      assert(shadow_stack_pointer() == ssp);
      assert(recurse(1000) == 1001);
#ifndef TEST_HAS_NO_EXCEPTIONS
      assert(catch_exception());
#endif
    }
    return std::move(caller);
  };

  const unsigned long long ssp = shadow_stack_pointer();
  for (int i = 0; i < 10; ++i) {
    fiber_context f(entry);
    fiber_context g(entry, std::span(memory), [](std::span<std::byte>) {});
    for (int depth = 0; f || g; ++depth) {
      if (f)
        nested_resume(f, depth);
      if (g)
        nested_resume(g, depth);
      assert(shadow_stack_pointer() == ssp);
      assert(recurse(1000) == 1001);
    }
    assert(counter == 20);
    counter = 0;

#ifndef TEST_HAS_NO_EXCEPTIONS
    // Unwind a fiber that is suspended in a nested call, and one that has not started.
    fiber_context h(entry), k(entry);
    for (int depth = 0; depth < 4; ++depth)
      nested_resume(h, depth);
    unwind(std::move(h));
    assert(counter == 10);
    unwind(std::move(k));
    assert(counter == 10);
    assert(shadow_stack_pointer() == ssp);
    counter = 0;
#endif
  }

  // The shadow stack is as large as the stack. That of a split stack does not grow, but is large enough for many calls.
  int calls = 0;
  fiber_context f([&](fiber_context&& caller) {
#ifdef __SPLIT_STACK__
    calls = recurse(100000);
#else
    calls = recurse_until(static_cast<char*>(__builtin_frame_address(0)) - __GCC_FIBER_STACK_SIZE * 3 / 4);
#endif
    return std::move(caller);
  });
  f = std::move(f).resume();
  assert(f.empty() && calls > 100);

  return 0;
}
