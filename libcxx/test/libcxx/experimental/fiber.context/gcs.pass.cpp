//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context
// REQUIRES: target={{aarch64-(.+-)?linux.*}}

// ADDITIONAL_COMPILE_FLAGS: -mbranch-protection=gcs

// <experimental/fiber_context>

// If the program runs with a guarded control stack, each fiber needs one of its own. The processor compares the
// address of each return with the address on the stack. The test also has to pass without a guarded control stack.

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <experimental/fiber_context>
#include <span>
#include <utility>

#include "test_macros.h"

using std::experimental::fiber_context;

// CHKFEAT clears the bit of a feature that is enabled. A processor without guarded control stacks and a program
// that does not use one keep the bit set.
[[gnu::noinline]] bool gcs_active() {
  register unsigned long features asm("x16") = 1;
  asm volatile("hint #40" : "+r"(features));
  return features == 0;
}

[[gnu::noinline]] unsigned long gcs_pointer() {
  unsigned long result;
  asm volatile("mrs %0, s3_3_c2_c5_1" : "=r"(result)); // GCSPR_EL0
  return result;
}

[[gnu::noinline]] int recurse(int depth) {
  int result = 0;
  if (depth > 0)
    result = recurse(depth - 1);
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

struct Counter {
  int& counter;
  ~Counter() { counter += recurse(9); }
};

alignas(16) std::byte memory[64 * 1024];

int main(int, char**) {
  const bool active       = gcs_active();
  const unsigned long ssp = active ? gcs_pointer() : 0;

  int counter = 0;
  auto entry  = [&](fiber_context&& caller) {
    Counter c{counter};
    const unsigned long sp = active ? gcs_pointer() : 0;
    assert(gcs_active() == active);
    if (active)
      assert(sp != 0 && sp != ssp);
    for (int depth = 0; depth < 5; ++depth) {
      nested_resume(caller, depth);
      assert(gcs_active() == active);
      if (active)
        assert(gcs_pointer() == sp);
      assert(recurse(1000) == 1001);
    }
    return std::move(caller);
  };

  for (int i = 0; i < 10; ++i) {
    fiber_context f(entry);
    fiber_context g(entry, std::span(memory), [](std::span<std::byte>) {});
    for (int depth = 0; f || g; ++depth) {
      if (f)
        nested_resume(f, depth);
      if (g)
        nested_resume(g, depth);
      assert(gcs_active() == active);
      if (active)
        assert(gcs_pointer() == ssp);
      assert(recurse(1000) == 1001);
    }
    assert(counter == (i + 1) * 2 * 10);
  }

  return 0;
}
