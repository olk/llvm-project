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

// template<class F, class D>
//   fiber_context(F&& entry, span<byte> stack, D&& deleter);

#include <cassert>
#include <cstddef>
#include <cstring>
#include <experimental/fiber_context>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>

#include "fiber_stack.h"
#include "test_macros.h"

using std::experimental::fiber_context;
using Stack = std::span<std::byte>;

const Stack memory = support::allocate_fiber_stack(64 * 1024);

// The order of the events when a fiber ends
struct Events {
  int next            = 0;
  int entry_destroyed = 0;
  int deleter_called  = 0;
  const void* data    = nullptr;
  std::size_t size    = 0;
  std::byte* local    = nullptr;
};

struct Entry {
  Events* events;
  explicit Entry(Events& e) : events(&e) {}
  Entry(Entry&& other) : events(std::exchange(other.events, nullptr)) {}
  ~Entry() {
    if (events != nullptr)
      events->entry_destroyed = ++events->next;
  }
  fiber_context operator()(fiber_context&& f) const {
    std::byte local[256];
    std::memset(local, 1, sizeof(local));
    events->local = local;
    f             = std::move(f).resume();
    return std::move(f);
  }
};

void test_stack(Stack stack) {
  Events events;
  // The deleter can only be moved. It releases the stack, so that nobody uses it any more.
  auto deleter = [&events, ptr = std::make_unique<int>(1)](Stack s) {
    events.deleter_called = ++events.next;
    events.data           = s.data();
    events.size           = s.size();
    assert(*ptr == 1);
    std::memset(s.data(), 0xff, s.size());
  };
  fiber_context f(Entry(events), stack, std::move(deleter));
  assert(!f.empty() && f.can_resume());

  f = std::move(f).resume();
  assert(events.next == 0);
#if !TEST_HAS_FEATURE(address_sanitizer) && !defined(__SPLIT_STACK__) // These store local variables elsewhere.
  assert(events.local >= stack.data() && events.local < stack.data() + stack.size());
#endif

  f = std::move(f).resume();
  assert(f.empty());
  assert(events.entry_destroyed == 1);
  assert(events.deleter_called == 2);
  assert(events.data == stack.data() && events.size == stack.size());
}

int num_deleted = 0;
void count(Stack) { ++num_deleted; }

#ifndef TEST_HAS_NO_EXCEPTIONS
struct ThrowingCopy {
  ThrowingCopy() = default;
  ThrowingCopy(const ThrowingCopy&) { throw 42; }
  fiber_context operator()(fiber_context&& f) const { return std::move(f); }
  void operator()(Stack) const { ++num_deleted; }
};

struct Counted {
  static inline int alive = 0;
  Counted() { ++alive; }
  Counted(const Counted&) { ++alive; }
  ~Counted() { --alive; }
  fiber_context operator()(fiber_context&& f) const { return std::move(f); }
  void operator()(Stack) const { ++num_deleted; }
};

template <class F, class D>
void test_exception(const F& entry, const D& deleter) {
  try {
    fiber_context f(entry, memory, deleter);
    assert(false);
  } catch (int value) {
    assert(value == 42);
  }
  // The stack still belongs to the caller.
  assert(num_deleted == 0);
}
#endif

int main(int, char**) {
  test_stack(memory);

#ifndef TEST_HAS_NO_EXCEPTIONS
  // length_error if the stack is shorter than an implementation-defined minimum
  auto entry = [](fiber_context&& f) { return std::move(f); };
  for (std::size_t size : {0, 1, 64, 1024}) {
    try {
      fiber_context f(entry, memory.first(size), count);
      assert(false);
    } catch (const std::length_error&) {
    }
    assert(num_deleted == 0);
  }

  // Exceptions from the initialization of the copies
  test_exception(ThrowingCopy(), count);
  test_exception(entry, ThrowingCopy());
  {
    const Counted counted;
    test_exception(counted, ThrowingCopy());
    assert(Counted::alive == 1);
    test_exception(ThrowingCopy(), counted);
    assert(Counted::alive == 1);
    {
      fiber_context f(counted, memory, counted);
      assert(Counted::alive == 3);
      f = std::move(f).resume();
      assert(Counted::alive == 1);
      assert(num_deleted == 1);
    }
  }
#endif

  return 0;
}
