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
// REQUIRES: has-libcxxabi
// XFAIL: availability-fiber-unwind-missing

// <experimental/fiber_context>

// void unwind(fiber_context&& f); // extension

// While the stack of a fiber is unwound, all handlers catch (...) are entered. The unwinding goes on when a handler ends,
// or when it throws an exception that nothing catches.

#include <cassert>
#include <exception>
#include <experimental/fiber_context>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using std::experimental::fiber_context;
using Events = std::vector<std::string>;

Events events;

void record(const char* event) { events.push_back(event); }

struct Marker {
  const char* name;
  ~Marker() { record(name); }
};

// An exception that records when it is destroyed
struct Tracked {
  const char* name;
  ~Tracked() { record(name); }
};

// The unwinding does not look like an exception.
void check_handler() { assert(std::current_exception() == nullptr && std::uncaught_exceptions() == 0); }

[[gnu::noinline]] void suspend(fiber_context& caller) {
  Marker marker{"suspend"};
  caller = std::move(caller).resume();
  record("unreachable");
}

using Function = void (*)(fiber_context& caller);

// Unwinds a fiber that is suspended in function. If in_handler is true, function is called in a handler for another
// exception of the fiber.
void test(Function function, bool in_handler, Events expected) {
  events.clear();
  fiber_context f([=](fiber_context&& caller) {
    Marker marker{"entry"};
    if (in_handler) {
      try {
        throw Tracked{"handled exception"};
      } catch (const Tracked&) {
        function(caller);
      }
    } else {
      function(caller);
    }
    record("unreachable");
    return std::move(caller);
  });
  f = std::move(f).resume();
  assert(events.empty() && !f.empty());
  unwind(std::move(f));
  assert(f.empty());
  check_handler();

  if (in_handler)
    expected.push_back("handled exception");
  expected.push_back("entry");
  assert(events == expected);
}

void test(Function function, const Events& expected) {
  test(function, false, expected);
  test(function, true, expected);
}

[[gnu::noinline]] void typed_handler(fiber_context& caller) {
  Marker marker{"function"};
  try {
    suspend(caller);
  } catch (const int&) {
    record("unreachable");
  } catch (const std::exception&) {
    record("unreachable");
  }
  record("unreachable");
}

[[gnu::noinline]] void end_of_handler(fiber_context& caller) {
  Marker marker{"function"};
  try {
    suspend(caller);
  } catch (...) {
    check_handler();
    record("handler");
  }
  record("unreachable");
}

[[gnu::noinline]] void return_from_handler(fiber_context& caller) {
  Marker marker{"function"};
  try {
    suspend(caller);
  } catch (...) {
    record("handler");
    return;
  }
}

[[gnu::noinline]] void rethrow(fiber_context& caller) {
  Marker marker{"function"};
  try {
    suspend(caller);
  } catch (...) {
    record("handler");
    throw;
  }
}

// Nothing else has to be done in this function, so that the compiler can merge the ends of the handlers.
[[gnu::noinline]] void two_handlers(fiber_context& caller) {
  try {
    suspend(caller);
  } catch (const std::exception&) {
    record("unreachable");
  } catch (...) {
    record("handler");
  }
}

[[gnu::noinline]] void loop(fiber_context& caller) {
  for (int i = 0; i != 2; ++i) {
    try {
      Marker outer{"outer block"};
      try {
        Marker inner{"inner block"};
        suspend(caller);
      } catch (...) {
        record("inner handler");
      }
    } catch (...) {
      record("outer handler");
      continue;
    }
  }
}

[[gnu::noinline]] void classify() {
  try {
    throw;
  } catch (const std::exception&) {
    record("unreachable");
  } catch (...) {
    record("other");
  }
  record("end of classify");
}

// A handler can rethrow and catch the unwinding. It goes on when the outer handler ends.
[[gnu::noinline]] void caught_again(fiber_context& caller) {
  try {
    suspend(caller);
  } catch (...) {
    classify();
    record("handler");
  }
}

[[gnu::noinline]] void other_exception(fiber_context& caller) {
  try {
    suspend(caller);
  } catch (...) {
    try {
      try {
        throw;
      } catch (...) {
        throw Tracked{"exception"};
      }
    } catch (const Tracked&) {
      record("caught");
    }
    check_handler();
    record("handler");
  }
}

[[gnu::noinline]] void uncaught(fiber_context& caller) {
  try {
    suspend(caller);
  } catch (...) {
    Marker local{"local"};
    throw Tracked{"exception"};
  }
}

[[gnu::noinline]] void uncaught_in_nested_handler(fiber_context& caller) {
  Marker marker{"function"};
  try {
    suspend(caller);
  } catch (...) {
    try {
      throw;
    } catch (...) {
      throw Tracked{"exception"};
    }
  }
}

[[gnu::noinline]] void uncaught_rethrow(fiber_context& caller) {
  Marker marker{"function"};
  try {
    suspend(caller);
  } catch (...) {
    try {
      throw Tracked{"exception"};
    } catch (const Tracked&) {
      record("caught");
      throw;
    }
  }
}

[[gnu::noinline]] void uncaught_exception_ptr(fiber_context& caller) {
  std::exception_ptr ptr;
  try {
    throw Tracked{"exception"};
  } catch (...) {
    ptr = std::current_exception();
  }
  Marker marker{"function"};
  try {
    suspend(caller);
  } catch (...) {
    std::rethrow_exception(ptr);
  }
}

// A handler resumes a fiber that ends, and one that waits in a handler for its own exception.
fiber_context other_fiber;

[[gnu::noinline]] void resume_in_handler(fiber_context& caller) {
  try {
    suspend(caller);
  } catch (...) {
    // No object represents the fiber that has called unwind().
    assert(caller.empty());
    assert(fiber_context([](fiber_context&& c) {
             check_handler();
             record("other fiber");
             return std::move(c);
           })
               .resume()
               .empty());
    other_fiber = fiber_context([](fiber_context&& c) {
                    try {
                      throw std::runtime_error("other fiber");
                    } catch (const std::exception& e) {
                      c = std::move(c).resume();
                      record(e.what());
                    }
                    return std::move(c);
                  }).resume();
    check_handler();
    record("handler");
    throw;
  }
}

// The fiber waits in a handler for its own exception, and the handler is in a try block.
void test_handled() {
  events.clear();
  fiber_context f([](fiber_context&& caller) {
    try {
      try {
        throw Tracked{"fiber's exception"};
      } catch (const Tracked&) {
        suspend(caller);
      }
    } catch (...) {
      check_handler();
      record("handler");
    }
    return std::move(caller);
  });
  f = std::move(f).resume();
  try {
    throw Tracked{"main's exception"};
  } catch (const Tracked& e) {
    unwind(std::move(f));
    assert(f.empty() && std::current_exception() != nullptr);
    assert(e.name == std::string("main's exception"));
    assert((events == Events{"suspend", "fiber's exception", "handler"}));
  }
  assert((events == Events{"suspend", "fiber's exception", "handler", "main's exception"}));
  check_handler();
}

int main(int, char**) {
  test(typed_handler, {"suspend", "function"});
  test(end_of_handler, {"suspend", "handler", "function"});
  test(return_from_handler, {"suspend", "handler", "function"});
  test(rethrow, {"suspend", "handler", "function"});
  test(two_handlers, {"suspend", "handler"});
  test(loop, {"suspend", "inner block", "inner handler", "outer block", "outer handler"});
  test(caught_again, {"suspend", "other", "end of classify", "handler"});
  test(other_exception, {"suspend", "caught", "exception", "handler"});
  test(uncaught, {"suspend", "exception", "local"});
  test(uncaught_in_nested_handler, {"suspend", "exception", "function"});
  test(uncaught_rethrow, {"suspend", "caught", "exception", "function"});
  test(uncaught_exception_ptr, {"suspend", "function", "exception"});

  for (bool in_handler : {false, true}) {
    test(resume_in_handler, in_handler, {"suspend", "other fiber", "handler"});
    events.clear();
    other_fiber = std::move(other_fiber).resume();
    assert(other_fiber.empty() && events == Events{"other fiber"});
  }
  test_handled();

  return 0;
}
