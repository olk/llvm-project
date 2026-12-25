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

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <experimental/fiber_context>
#include <memory>
#include <utility>

#include "test_macros.h"

using std::experimental::fiber_context;

int num_calls = 0;

fiber_context function(fiber_context&& f) {
  ++num_calls;
  return std::move(f);
}

// Records what happens to the copy that the fiber calls.
struct Events {
  int copies = 0, moves = 0, calls = 0, destructions = 0;
};

struct Entry {
  Events* events;
  explicit Entry(Events& e) : events(&e) {}
  Entry(const Entry& other) : events(other.events) { ++events->copies; }
  Entry(Entry&& other) : events(other.events) { ++events->moves; }
  ~Entry() { ++events->destructions; }
  fiber_context operator()(fiber_context&& f) const {
    ++events->calls;
    f = std::move(f).resume();
    ++events->calls;
    return std::move(f);
  }
};

template <std::size_t Size>
struct Large {
  unsigned char bytes[Size];
  unsigned char* result;
  fiber_context operator()(fiber_context&& f) const {
    unsigned char copy[1024];
    std::memcpy(copy, bytes + Size - sizeof(copy), sizeof(copy));
    *result = copy[sizeof(copy) - 1];
    return std::move(f);
  }
};

template <std::size_t Size>
void test_large() {
  unsigned char result = 0;
  auto entry           = std::make_unique<Large<Size>>();
  entry->result        = &result;
  std::memset(entry->bytes, 1, Size - 1);
  entry->bytes[Size - 1] = 42;
  assert(fiber_context(*entry).resume().empty());
  assert(result == 42);
}

template <class T>
bool is_aligned(const T* ptr, std::size_t alignment) {
  return reinterpret_cast<std::uintptr_t>(ptr) % alignment == 0;
}

struct alignas(256) Overaligned {
  bool* ok;
  fiber_context operator()(fiber_context&& f) const {
    alignas(128) unsigned char local[16];
    std::memset(local, 0, sizeof(local));
    *ok = is_aligned(this, 256) && is_aligned(local, 128);
    return std::move(f);
  }
};

#ifndef TEST_HAS_NO_EXCEPTIONS
struct ThrowingCopy {
  ThrowingCopy() = default;
  ThrowingCopy(const ThrowingCopy&) { throw 42; }
  fiber_context operator()(fiber_context&& f) const { return std::move(f); }
};
#endif

int main(int, char**) {
  {
    // Functions and pointers to functions
    fiber_context f1(function);
    fiber_context f2(&function);
    assert(!f1.empty() && !f2.empty() && num_calls == 0);
    assert(std::move(f1).resume().empty() && num_calls == 1);
    assert(std::move(f2).resume().empty() && num_calls == 2);
  }
  {
    // The fiber calls a copy, which is destroyed when the fiber ends.
    Events events;
    {
      const Entry entry(events);
      fiber_context f(entry);
      assert(events.copies == 1 && events.moves == 0 && events.calls == 0 && events.destructions == 0);
      f = std::move(f).resume();
      assert(events.copies == 1 && events.moves == 0 && events.calls == 1 && events.destructions == 0);
      f = std::move(f).resume();
      assert(events.copies == 1 && events.moves == 0 && events.calls == 2 && events.destructions == 1);
    }
    assert(events.destructions == 2);
  }
  {
    // An rvalue is moved.
    Events events;
    {
      Entry entry(events);
      fiber_context f(std::move(entry));
      assert(events.copies == 0 && events.moves == 1);
      f = std::move(f).resume();
      f = std::move(f).resume();
      assert(events.destructions == 1);
    }
    assert(events.copies == 0 && events.moves == 1 && events.calls == 2 && events.destructions == 2);
  }
  {
    // An entry function that can only be moved
    int result = 0;
    fiber_context f([&result, ptr = std::make_unique<int>(7)](fiber_context&& caller) {
      result = *ptr;
      return std::move(caller);
    });
    f = std::move(f).resume();
    assert(result == 7);
  }

  // Large and over-aligned entry functions
  test_large<4096>();
  test_large<256 * 1024>();
  {
    bool ok = false;
    assert(fiber_context(Overaligned{&ok}).resume().empty());
    assert(ok);
  }

#ifndef TEST_HAS_NO_EXCEPTIONS
  {
    // The constructor throws any exception from the initialization of the copy.
    const ThrowingCopy entry;
    try {
      fiber_context f(entry);
      assert(false);
    } catch (int value) {
      assert(value == 42);
    }
  }
#endif

  return 0;
}
