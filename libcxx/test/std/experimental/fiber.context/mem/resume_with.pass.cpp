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

#include <cassert>
#include <experimental/fiber_context>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

using std::experimental::fiber_context;
using Order = std::vector<int>;

// The function runs in the fiber that is resumed, before the entry function or before resume() returns. exceptions.pass.cpp
// tests that it can throw an exception there.
void test_order() {
  Order order;
  fiber_context f([&](fiber_context&& caller) {
    order.push_back(3);
    caller = std::move(caller).resume();
    order.push_back(6);
    return std::move(caller);
  });
  order.push_back(1);
  f = std::move(f).resume_with([&](fiber_context&& caller) {
    assert(!caller.empty() && f.empty());
    order.push_back(2);
    return std::move(caller);
  });
  order.push_back(4);
  f = std::move(f).resume_with([&](fiber_context&& caller) {
    assert(!caller.empty() && f.empty());
    order.push_back(5);
    return std::move(caller);
  });
  assert(f.empty());
  assert((order == Order{1, 2, 3, 4, 5, 6}));
}

// The fiber gets what the function returns: an empty object or another fiber.
void test_result() {
  {
    fiber_context main_fiber;
    fiber_context f([&](fiber_context&& caller) {
      assert(caller.empty());
      caller = std::move(main_fiber).resume();
      assert(caller.empty());
      return std::move(main_fiber);
    });
    auto keep = [&](fiber_context&& caller) {
      main_fiber = std::move(caller);
      return fiber_context();
    };
    f = std::move(f).resume_with(keep);
    assert(!f.empty());
    f = std::move(f).resume_with(keep);
    assert(f.empty() && main_fiber.empty());
  }
  {
    Order order;
    fiber_context main_fiber;
    fiber_context other([&](fiber_context&& caller) {
      order.push_back(2);
      return std::move(caller);
    });
    fiber_context f([&](fiber_context&& caller) {
      order.push_back(1);
      caller = std::move(caller).resume();
      assert(caller.empty());
      order.push_back(3);
      return std::move(main_fiber);
    });
    f = std::move(f).resume_with([&](fiber_context&& caller) {
      main_fiber = std::move(caller);
      return std::move(other);
    });
    assert(f.empty() && other.empty() && main_fiber.empty());
    assert((order == Order{1, 2, 3}));
  }
}

// The function can resume other fibers.
void test_nested() {
  Order order;
  auto suspend = [&](int number) {
    return [&order, number](fiber_context&& caller) {
      order.push_back(number);
      caller = std::move(caller).resume();
      order.push_back(number + 1);
      return std::move(caller);
    };
  };
  fiber_context first  = fiber_context(suspend(10)).resume();
  fiber_context second = fiber_context(suspend(20)).resume();
  first                = std::move(first).resume_with([&](fiber_context&& caller) {
    order.push_back(1);
    second = std::move(second).resume_with([&](fiber_context&& f) {
      order.push_back(2);
      return std::move(f);
    });
    assert(second.empty());
    order.push_back(3);
    return std::move(caller);
  });
  assert(first.empty());
  assert((order == Order{10, 20, 1, 2, 21, 3, 11}));
}

fiber_context function(fiber_context&& f) { return std::move(f); }

struct Pinned {
  int num_calls    = 0;
  Pinned()         = default;
  Pinned(Pinned&&) = delete;
  fiber_context operator()(fiber_context&& f) {
    ++num_calls;
    return std::move(f);
  }
};

struct RvalueOnly {
  std::unique_ptr<int> ptr;
  int* result;
  fiber_context operator()(fiber_context&& f) && {
    *result = *ptr;
    return std::move(f);
  }
};

struct ReturnsReference {
  fiber_context&& operator()(fiber_context&& f) const { return std::move(f); }
};

void test_callables() {
  fiber_context f([](fiber_context&& caller) {
    for (int i = 0; i != 6; ++i)
      caller = std::move(caller).resume();
    return std::move(caller);
  });

  f = std::move(f).resume_with(function);
  f = std::move(f).resume_with(&function);
  f = std::move(f).resume_with(std::identity());
  f = std::move(f).resume_with(ReturnsReference());
  assert(!f.empty());

  // The function is not copied, and its value category is preserved.
  Pinned pinned;
  f = std::move(f).resume_with(pinned);
  assert(!f.empty() && pinned.num_calls == 1);
  int result = 0;
  f          = std::move(f).resume_with(RvalueOnly{std::make_unique<int>(7), &result});
  assert(!f.empty() && result == 7);

  f = std::move(f).resume_with(std::identity());
  assert(f.empty());
}

int main(int, char**) {
  test_order();
  test_result();
  test_nested();
  test_callables();

  return 0;
}
