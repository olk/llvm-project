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

// template<class F>
//   explicit fiber_context(F&& entry);
//
// Mandates:
// - is_constructible_v<decay_t<F>, F> is true.
// - is_invocable_v<decay_t<F>, fiber_context&&> is true and invoke_result_t<decay_t<F>, fiber_context&&>&& denotes
//   fiber_context&&.
//
// template<class F, class D>
//   fiber_context(F&& entry, span<byte> stack, D&& deleter);
//
// Mandates: The above, and
// - is_constructible_v<decay_t<D>, D> is true.
// - is_invocable_v<decay_t<D>, span<byte>> is true.

#include <cstddef>
#include <experimental/fiber_context>
#include <memory>
#include <span>
#include <utility>

using std::experimental::fiber_context;

struct MoveOnly {
  std::unique_ptr<int> ptr;
  fiber_context operator()(fiber_context&& f) const { return std::move(f); }
  void operator()(std::span<std::byte>) const {}
};

void test(std::span<std::byte> stack) {
  auto entry   = [](fiber_context&& f) { return std::move(f); };
  auto deleter = [](std::span<std::byte>) {};
  const MoveOnly move_only;

  // expected-error@*:* 2 {{decay_t<F> must be constructible from F}}
  fiber_context f1(move_only);                 // expected-note {{requested here}}
  fiber_context f2(move_only, stack, deleter); // expected-note {{requested here}}

  // expected-error@*:* 5 {{decay_t<F> must be invocable with an rvalue of type fiber_context and return a fiber_context}}
  fiber_context f3([] {});                                                 // expected-note {{requested here}}
  fiber_context f4([](fiber_context&&) {});                                // expected-note {{requested here}}
  fiber_context f5([](fiber_context&) { return 1; });                      // expected-note {{requested here}}
  fiber_context f6([](fiber_context&& f) -> fiber_context& { return f; }); // expected-note {{requested here}}
  fiber_context f7([](fiber_context&&) { return 1; }, stack, deleter);     // expected-note {{requested here}}

  // expected-error@*:* {{decay_t<D> must be constructible from D}}
  fiber_context f8(entry, stack, move_only); // expected-note {{requested here}}

  // expected-error@*:* {{decay_t<D> must be invocable with a span<byte>}}
  fiber_context f9(entry, stack, [](int) {}); // expected-note {{requested here}}

  // Errors behind the static assertions do not matter.
  // expected-error@*:* 0+ {{}}
  // expected-note@*:* 0+ {{}}
}
