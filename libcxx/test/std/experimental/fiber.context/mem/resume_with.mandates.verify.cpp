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

// template<class Fn>
//   fiber_context resume_with(Fn&& fn) &&;
//
// Mandates: is_invocable_v<decay_t<Fn>, fiber_context&&> is true and invoke_result_t<decay_t<Fn>, fiber_context&&>&&
// denotes fiber_context&&.

#include <experimental/fiber_context>
#include <utility>

using std::experimental::fiber_context;

struct LvalueOnly {
  fiber_context operator()(fiber_context&& f) & { return std::move(f); }
};

void test(fiber_context f) {
  LvalueOnly lvalue_only;
  // expected-error@*:* 4 {{decay_t<Fn> must be invocable with an rvalue of type fiber_context and return a fiber_context}}
  (void)std::move(f).resume_with([] {});                                          // expected-note {{requested here}}
  (void)std::move(f).resume_with([](fiber_context&) { return fiber_context(); }); // expected-note {{requested here}}
  (void)std::move(f).resume_with([](fiber_context&&) {});                         // expected-note {{requested here}}
  (void)std::move(f).resume_with(lvalue_only);                                    // expected-note {{requested here}}

  // Errors behind the static assertions do not matter.
  // expected-error@*:* 0+ {{}}
  // expected-note@*:* 0+ {{}}
}
