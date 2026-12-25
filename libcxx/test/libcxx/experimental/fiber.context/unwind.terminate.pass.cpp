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

// check_assertion.h requires Unix headers and regex support.
// REQUIRES: has-unix-headers
// UNSUPPORTED: no-localization

// <experimental/fiber_context>

// void unwind(fiber_context&& f); // extension

// The situations in which a fiber cannot be unwound

#include <experimental/fiber_context>
#include <stdexcept>
#include <utility>

#include "check_assertion.h"
#include "make_test_thread.h"
#include "test_macros.h"

using std::experimental::fiber_context;

// EXPECT_STD_TERMINATE distinguishes this from std::terminate.
[[noreturn]] void unreachable() { __builtin_trap(); }

[[gnu::noinline]] void suspend(fiber_context& caller) {
  caller = std::move(caller).resume();
  unreachable();
}

template <class Function>
void unwind_function(Function function) {
  fiber_context f([=](fiber_context&& caller) {
    function(caller);
    unreachable();
    return std::move(caller);
  });
  f = std::move(f).resume();
  unwind(std::move(f));
  unreachable();
}

struct ThrowingDestructor {
  ~ThrowingDestructor() noexcept(false) { throw 1; }
};

int main(int, char**) {
  // The unwinding cannot leave a noexcept function.
  EXPECT_STD_TERMINATE([] { unwind_function([](fiber_context& caller) noexcept { suspend(caller); }); });
  EXPECT_STD_TERMINATE([] {
    unwind_function([](fiber_context& caller) noexcept {
      try {
        suspend(caller);
      } catch (...) {
      }
      unreachable();
    });
  });

  // Another handler would catch the exception that a handler throws, and the fiber would continue.
  EXPECT_STD_TERMINATE([] {
    unwind_function([](fiber_context& caller) {
      try {
        try {
          suspend(caller);
        } catch (...) {
          throw std::runtime_error("");
        }
      } catch (const std::runtime_error&) {
        unreachable();
      }
    });
  });

  // An exception that nothing catches is destroyed, but the destructor throws an exception, too.
  EXPECT_STD_TERMINATE([] {
    unwind_function([](fiber_context& caller) {
      try {
        suspend(caller);
      } catch (...) {
        throw ThrowingDestructor();
      }
    });
  });

  // The first fiber of the thread
  EXPECT_STD_TERMINATE([] {
    fiber_context f([](fiber_context&& caller) {
      unwind(std::move(caller));
      unreachable();
      return std::move(caller);
    });
    f = std::move(f).resume();
    unreachable();
  });

#ifndef TEST_HAS_NO_THREADS
  // The first fiber of another thread
  EXPECT_STD_TERMINATE([] {
    support::make_test_thread([] {
      fiber_context f([](fiber_context&& caller) {
        unwind(std::move(caller));
        unreachable();
        return std::move(caller);
      });
      f = std::move(f).resume();
      unreachable();
    }).join();
  });
#endif

  // A handler of the fiber that is unwound resumes another fiber, which unwinds the first one again.
  EXPECT_STD_TERMINATE([] {
    unwind_function([](fiber_context& caller) {
      try {
        suspend(caller);
      } catch (...) {
        fiber_context g([](fiber_context&& f) {
          unwind(std::move(f));
          unreachable();
          return std::move(f);
        });
        g = std::move(g).resume();
        unreachable();
      }
    });
  });

  // The usual rules apply to the objects in a handler.
  EXPECT_STD_TERMINATE([] {
    unwind_function([](fiber_context& caller) {
      try {
        suspend(caller);
      } catch (...) {
        fiber_context g = fiber_context([](fiber_context&& c) { return std::move(c).resume(); }).resume();
        if (g.empty())
          unreachable();
      }
    });
  });

  return 0;
}
