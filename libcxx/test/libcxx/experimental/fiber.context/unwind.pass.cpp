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
// XFAIL: availability-fiber-unwind-missing

// <experimental/fiber_context>

// void unwind(fiber_context&& f); // extension

// This ends a suspended fiber. The objects on its stack are destroyed.

#include <cassert>
#include <cstddef>
#include <exception>
#include <experimental/fiber_context>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "fiber_stack.h"

using std::experimental::fiber_context;
using Events = std::vector<std::string>;

Events events;

struct Marker {
  std::string name;
  ~Marker() {
    assert(std::uncaught_exceptions() == 0 && std::current_exception() == nullptr);
    events.push_back(name);
  }
};

[[gnu::noinline]] void suspend(fiber_context& caller, const char* name) {
  Marker marker{name};
  caller = std::move(caller).resume();
  assert(false); // unreachable
}

struct Entry {
  std::unique_ptr<Marker> marker = std::make_unique<Marker>("entry function");
  fiber_context operator()(fiber_context&& caller) const {
    Marker first{"first"};
    {
      Marker second{"second"};
      suspend(caller, "suspend");
    }
    assert(false); // unreachable
    return std::move(caller);
  }
};

void delete_stack(std::span<std::byte>) { events.push_back("deleter"); }

const std::span<std::byte> stack = support::allocate_fiber_stack(64 * 1024);

void check(const fiber_context& f, const Events& expected) {
  assert(f.empty());
  assert(events == expected);
  assert(std::uncaught_exceptions() == 0 && std::current_exception() == nullptr);
  events.clear();
}

// The destructor of an object on the stack of a fiber unwinds another one.
struct Owner {
  fiber_context f;
  ~Owner() {
    events.push_back("begin");
    unwind(std::move(f));
    assert(f.empty());
    events.push_back("end");
  }
};

int main(int, char**) {
  {
    // The objects are destroyed in the reverse order, then the entry function, and then the stack is released.
    fiber_context f(Entry(), stack, delete_stack);
    f = std::move(f).resume();
    assert(events.empty());
    unwind(std::move(f));
    check(f, {"suspend", "second", "first", "entry function", "deleter"});
  }
  {
    fiber_context f{Entry()};
    f = std::move(f).resume();
    unwind(std::move(f));
    check(f, {"suspend", "second", "first", "entry function"});
  }
  {
    // The entry function of a fiber that has not started is not called.
    fiber_context f(Entry(), stack, delete_stack);
    unwind(std::move(f));
    check(f, {"entry function", "deleter"});
    fiber_context g{Entry()};
    unwind(std::move(g));
    check(g, {"entry function"});
  }
  {
    // A fiber can be unwound by another one than the one that has resumed it.
    fiber_context f = fiber_context(Entry()).resume();
    fiber_context g([&](fiber_context&& caller) {
      unwind(std::move(f));
      events.push_back("after unwind");
      return std::move(caller);
    });
    g = std::move(g).resume();
    check(g, {"suspend", "second", "first", "entry function", "after unwind"});
    assert(f.empty());
  }
  {
    fiber_context f([](fiber_context&& caller) {
      Marker marker{"marker"};
      Owner owner{fiber_context([](fiber_context&& c) {
                    suspend(c, "inner fiber");
                    return std::move(c);
                  }).resume()};
      Marker local{"local"};
      suspend(caller, "outer fiber");
      return std::move(caller);
    });
    f = std::move(f).resume();
    assert(events.empty());
    unwind(std::move(f));
    check(f, {"outer fiber", "local", "begin", "inner fiber", "end", "marker"});
  }

  return 0;
}
