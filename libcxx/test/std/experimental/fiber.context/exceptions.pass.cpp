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

// <experimental/fiber_context>

// Each fiber has its own uncaught exceptions and its own currently handled exception.

#include <cassert>
#include <exception>
#include <experimental/fiber_context>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "test_macros.h"

using std::experimental::fiber_context;
using Events = std::vector<std::string>;

struct Error : std::runtime_error {
  using std::runtime_error::runtime_error;
};

// Returns the message of the currently handled exception.
std::string handled() {
  if (std::current_exception() == nullptr)
    return "none";
  try {
    throw;
  } catch (const std::exception& e) {
    return e.what();
  }
}

// An exception that leaves the function given to resume_with leaves the resume() of the other fiber.
void test_resume_with() {
  std::string message;
  fiber_context main_fiber;
  fiber_context f([&](fiber_context&& caller) {
    try {
      caller = std::move(caller).resume();
      assert(false);
    } catch (const Error& e) {
      message = e.what();
    }
    return std::move(main_fiber);
  });
  f = std::move(f).resume();
  f = std::move(f).resume_with([&](fiber_context&& caller) -> fiber_context {
    main_fiber = std::move(caller);
    throw Error("from main");
  });
  assert(f.empty() && main_fiber.empty());
  assert(message == "from main");
  assert(std::uncaught_exceptions() == 0 && std::current_exception() == nullptr);
}

struct Recorder {
  Events& events;
  const char* name;
  ~Recorder() { events.push_back(name + std::to_string(std::uncaught_exceptions())); }
};

struct Stop {};

TEST_NOINLINE void inner(fiber_context& caller, Events& events) {
  Recorder recorder{events, "inner"};
  caller = std::move(caller).resume();
  events.push_back("unreachable");
}

TEST_NOINLINE void middle(fiber_context& caller, Events& events) {
  Recorder recorder{events, "middle"};
  try {
    inner(caller, events);
  } catch (...) {
    events.push_back("rethrow");
    throw;
  }
}

// This is how a program ends a suspended fiber: the exception destroys the objects on its stack.
void test_cancel() {
  Events events;
  fiber_context main_fiber;
  fiber_context f([&](fiber_context&& caller) {
    try {
      Recorder recorder{events, "outer"};
      middle(caller, events);
    } catch (Stop) {
    }
    return std::move(main_fiber);
  });
  f = std::move(f).resume();
  assert(events.empty());
  f = std::move(f).resume_with([&](fiber_context&& caller) -> fiber_context {
    main_fiber = std::move(caller);
    throw Stop();
  });
  assert(f.empty());
  assert((events == Events{"inner1", "rethrow", "middle1", "outer1"}));
}

// Both fibers have a currently handled exception.
void test_handled() {
  Events events;
  fiber_context f([&](fiber_context&& caller) {
    assert(std::current_exception() == nullptr);
    try {
      throw Error("fiber");
    } catch (...) {
      caller = std::move(caller).resume();
      events.push_back(handled());
    }
    assert(std::current_exception() == nullptr);
    return std::move(caller);
  });
  try {
    throw Error("main");
  } catch (...) {
    f = std::move(f).resume();
    events.push_back(handled());
    f = std::move(f).resume_with([&](fiber_context&& caller) {
      events.push_back(handled());
      return std::move(caller);
    });
    events.push_back(handled());
  }
  assert(f.empty());
  assert(std::current_exception() == nullptr);
  assert((events == Events{"main", "fiber", "fiber", "main"}));
}

struct Tracked {
  Events* events;
  const char* name;
  Tracked(Events& e, const char* n) : events(&e), name(n) {}
  Tracked(const Tracked&) = default;
  ~Tracked() { events->push_back(name); }
};

// The handlers do not end in the reverse order.
void test_end_of_handlers() {
  Events events;
  fiber_context f([&](fiber_context&& caller) {
    try {
      throw Tracked(events, "fiber's exception");
    } catch (Tracked&) {
      caller = std::move(caller).resume();
      events.push_back("fiber");
    }
    return std::move(caller);
  });
  try {
    throw Tracked(events, "main's exception");
  } catch (Tracked&) {
    f = std::move(f).resume();
    events.push_back("main");
  }
  f = std::move(f).resume();
  assert(f.empty());
  assert((events == Events{"main", "main's exception", "fiber", "fiber's exception"}));
}

// Two fibers resume each other in a destructor that runs because of an exception, and in a handler.
struct Pair {
  Events events;
  fiber_context other;

  void record(const char* name, const char* place) {
    events.push_back(std::string(name) + place + std::to_string(std::uncaught_exceptions()) + handled());
  }

  void resume_other(const char* name, const char* place) {
    record(name, place);
    std::move(other).resume_with([this](fiber_context&& caller) {
      other = std::move(caller);
      return fiber_context();
    });
    record(name, place);
  }

  void run(const char* name) {
    struct Guard {
      Pair& pair;
      const char* name;
      ~Guard() { pair.resume_other(name, ": destructor "); }
    };
    try {
      Guard guard{*this, name};
      throw Error(name);
    } catch (const Error&) {
      resume_other(name, ": handler ");
    }
  }
};

void test_alternate() {
  Pair pair;
  pair.other = fiber_context([&](fiber_context&&) {
    pair.run("fiber");
    return std::move(pair.other);
  });
  pair.resume_other("main", ": ");
  pair.run("main");
  assert(pair.other.empty());
  assert((pair.events ==
          Events{"main: 0none",
                 "fiber: destructor 1none",
                 "main: 0none",
                 "main: destructor 1none",
                 "fiber: destructor 1none",
                 "fiber: handler 0fiber",
                 "main: destructor 1none",
                 "main: handler 0main",
                 "fiber: handler 0fiber",
                 "main: handler 0main"}));
}

int main(int, char**) {
  test_resume_with();
  test_cancel();
  test_handled();
  test_end_of_handlers();
  test_alternate();

  return 0;
}
