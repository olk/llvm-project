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

// check_assertion.h requires Unix headers and regex support.
// REQUIRES: has-unix-headers
// UNSUPPORTED: no-localization

// <experimental/fiber_context>

// void unwind(fiber_context&& f); // extension

// The situations in which a fiber cannot be unwound

#include <cassert>
#include <cstddef>
#include <experimental/fiber_context>
#include <stdexcept>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>

#include "check_assertion.h"
#include "fiber_stack.h"
#include "make_test_thread.h"
#include "test_macros.h"

using std::experimental::fiber_context;

#if TEST_HAS_FEATURE(address_sanitizer)
// Nothing destroys the exceptions that end the program. Do not report them as leaks.
extern "C" int __lsan_is_turned_off() { return 1; }
#endif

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

void unwind_first_fiber() {
  fiber_context f([](fiber_context&& caller) {
    unwind(std::move(caller));
    unreachable();
    return std::move(caller);
  });
  f = std::move(f).resume();
  unreachable();
}

#ifdef __i386__
[[gnu::fastcall]]
#endif
void unwind_first_fiber_on_stack(void*, void*) {
  unwind_first_fiber();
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

  // The first fiber of the thread. The startup code of NetBSD/amd64 does not mark the end of the stack.
#if !defined(__NetBSD__) || !defined(__x86_64__)
  EXPECT_STD_TERMINATE([] { unwind_first_fiber(); });
#endif

#ifndef TEST_HAS_NO_THREADS
  // The first fiber of another thread
  EXPECT_STD_TERMINATE([] { support::make_test_thread(unwind_first_fiber).join(); });
#endif

  // The stack of the first fiber can end where the memory ends. Some systems create threads with such a stack.
  // Split stacks and shadow stacks need more than __builtin_fiber_switch.
#if !defined(__SPLIT_STACK__) && !(defined(__CET__) && (__CET__ & 2)) && !defined(__ARM_FEATURE_GCS_DEFAULT)
  EXPECT_STD_TERMINATE([] {
    const std::size_t page_size = getpagesize();
    std::byte* const stack_end  = support::allocate_fiber_stack(64 * page_size).last(page_size).data();
    assert(mprotect(stack_end, page_size, PROT_NONE) == 0);
    void *self[6], *state[6];
    __builtin_fiber_init(state, stack_end, reinterpret_cast<void (*)(void*, void*)>(&unwind_first_fiber_on_stack));
    __builtin_fiber_switch(self, state, nullptr);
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
