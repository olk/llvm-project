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

// fiber_context resume() &&;

#include <cassert>
#include <experimental/fiber_context>
#include <utility>
#include <vector>

using std::experimental::fiber_context;

// The variables of both fibers keep their values.
struct Sequence {
  unsigned a = 0, b = 1;
  double c = 0.5;
  unsigned next() {
    a = std::exchange(b, a + b);
    c *= 1.25;
    return a + static_cast<unsigned>(c);
  }
};

void test_values() {
  unsigned value = 0;
  fiber_context f([&](fiber_context&& caller) {
    Sequence sequence;
    for (int i = 0; i != 20; ++i) {
      value  = sequence.next();
      caller = std::move(caller).resume();
    }
    return std::move(caller);
  });
  Sequence sequence;
  int count = 0;
  while ((f = std::move(f).resume())) {
    assert(value == sequence.next());
    ++count;
  }
  assert(count == 20);
}

using Order = std::vector<int>;

void test_order() {
  Order order;
  fiber_context f([&](fiber_context&& caller) {
    order.push_back(2);
    caller = std::move(caller).resume();
    order.push_back(4);
    return std::move(caller);
  });
  order.push_back(1);
  f = std::move(f).resume();
  assert(!f.empty());
  order.push_back(3);
  f = std::move(f).resume();
  assert(f.empty());
  order.push_back(5);
  assert((order == Order{1, 2, 3, 4, 5}));
}

// The entry function can return another object than the one that it has received. A fiber that is resumed because another
// one has ended gets an empty object.
void test_successor() {
  Order order;
  fiber_context main_fiber;
  fiber_context second([&](fiber_context&& previous) {
    assert(previous.empty());
    order.push_back(2);
    return std::move(main_fiber);
  });
  fiber_context first([&](fiber_context&& caller) {
    main_fiber = std::move(caller);
    order.push_back(1);
    return std::move(second);
  });
  assert(std::move(first).resume().empty());
  assert(first.empty() && second.empty() && main_fiber.empty());
  assert((order == Order{1, 2}));
}

// The fiber that resumes another one is not always the one that the other one has resumed.
void test_ring() {
  Order order;
  fiber_context main_fiber, first, second;
  first  = fiber_context([&](fiber_context&& caller) {
    order.push_back(1);
    main_fiber             = std::move(caller);
    fiber_context previous = std::move(second).resume();
    order.push_back(4);
    return previous; // the main fiber
  });
  second = fiber_context([&](fiber_context&& caller) {
    order.push_back(2);
    first                  = std::move(caller);
    fiber_context previous = std::move(main_fiber).resume();
    order.push_back(6);
    return previous; // the main fiber
  });

  second = std::move(first).resume();
  order.push_back(3);
  assert(!first.empty() && !second.empty() && main_fiber.empty());
  assert(std::move(first).resume().empty());
  order.push_back(5);
  assert(std::move(second).resume().empty());
  assert((order == Order{1, 2, 3, 4, 5, 6}));
}

int main(int, char**) {
  test_order();
  test_values();
  test_successor();
  test_ring();

  return 0;
}
