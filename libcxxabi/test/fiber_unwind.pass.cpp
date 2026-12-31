//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// libc++ uses an exception of its own class to unwind a fiber, and _Unwind_ForcedUnwind. When a handler catch (...)
// ends, __cxa_end_catch goes on with the unwinding. The handlers are counted like those of other exceptions.

// UNSUPPORTED: no-exceptions, c++03, c++11, c++14
// Only these targets have fibers.
// REQUIRES: target={{(i.86|x86_64|aarch64|riscv64|loongarch64|s390x|powerpc64|powerpc64le|mips.*|sparc64|sparcv9)-(.+-)?(linux-(gnu|musl)(abi64)?|linux-android.*|freebsd.*|openbsd.*)}} || target={{(x86_64|arm64)-apple-macosx.*}}
// The released libraries do not know the exception.
// XFAIL: using-built-library-before-llvm-24

#include <cassert>
#include <csetjmp>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cxxabi.h>
#include <exception>
#include <string>
#include <unwind.h>

static std::string events;
static std::jmp_buf end_of_unwinding;
static std::uintptr_t end_of_stack;

static _Unwind_Reason_Code
stop(int, _Unwind_Action, _Unwind_Exception_Class, _Unwind_Exception* exception, _Unwind_Context* context, void*) {
  if (_Unwind_GetCFA(context) < end_of_stack)
    return _URC_NO_REASON;
  abi::__cxa_free_exception(exception + 1);
  std::longjmp(end_of_unwinding, 1);
}

static void go_on(_Unwind_Reason_Code, _Unwind_Exception* exception) {
  _Unwind_ForcedUnwind(exception, stop, nullptr);
  std::abort();
}

__attribute__((noinline)) static void unwind() {
  _Unwind_Exception* exception  = static_cast<_Unwind_Exception*>(abi::__cxa_allocate_exception(1)) - 1;
  std::uint64_t exception_class = 0x434C4E4746494200; // CLNGFIB\0
  std::memcpy(&exception->exception_class, &exception_class, sizeof(exception_class));
  exception->exception_cleanup = go_on;
  go_on(_URC_NO_REASON, exception);
}

// Calls a function that unwinds the stack up to this function.
__attribute__((noinline)) static void test(void (*function)(), const std::string& expected) {
  events.clear();
  end_of_stack = reinterpret_cast<std::uintptr_t>(__builtin_frame_address(0));
  if (setjmp(end_of_unwinding) == 0) {
    function();
    std::abort();
  }
  assert(events == expected);
  assert(std::uncaught_exceptions() == 0);
  assert(std::current_exception() == nullptr);
}

struct Object {
  const char* name;
  ~Object() { events += name; }
};

static void end_of_handler() {
  Object object{"a"};
  try {
    unwind();
  } catch (const Object&) {
    std::abort();
  } catch (...) {
    assert(std::uncaught_exceptions() == 0);
    assert(std::current_exception() == nullptr);
    events += "h";
  }
  std::abort();
}

static void rethrow() {
  try {
    try {
      unwind();
    } catch (...) {
      Object object{"a"};
      throw;
    }
  } catch (...) {
    events += "h";
  }
  std::abort();
}

// The unwinding goes on when the outer handler ends.
static void catch_again() {
  try {
    unwind();
  } catch (...) {
    try {
      throw;
    } catch (...) {
      events += "1";
    }
    events += "2";
  }
  std::abort();
}

static void in_other_handler() {
  try {
    throw Object{"x"};
  } catch (const Object&) {
    catch_again();
  }
}

// Nothing catches the exceptions that the handlers of the following functions throw.
static void throw_exception() {
  try {
    unwind();
  } catch (...) {
    Object object{"a"};
    throw Object{"x"};
  }
}

static void rethrow_exception() {
  Object object{"a"};
  try {
    unwind();
  } catch (...) {
    try {
      throw Object{"x"};
    } catch (const Object&) {
      events += "h";
      throw;
    }
  }
}

static void rethrow_exception_ptr() {
  std::exception_ptr ptr;
  try {
    throw Object{"x"};
  } catch (...) {
    ptr = std::current_exception();
  }
  Object object{"a"};
  try {
    unwind();
  } catch (...) {
    std::rethrow_exception(ptr);
  }
}

static void throw_in_other_handler() {
  try {
    throw Object{"y"};
  } catch (const Object&) {
    throw_exception();
  }
}

int main(int, char**) {
  test(end_of_handler, "ha");
  test(rethrow, "ah");
  test(catch_again, "12");
  test(in_other_handler, "12x");
  test(throw_exception, "xa");
  test(rethrow_exception, "hxa");
  test(rethrow_exception_ptr, "ax");
  test(throw_in_other_handler, "xay");

  // The program is terminated if a handler throws an exception that another handler would catch.
  events.clear();
  end_of_stack = UINTPTR_MAX;
  std::set_terminate([] {
    assert(events == "a");
    std::_Exit(0); // The exceptions still exist. LeakSanitizer would report them at a normal exit.
  });
  try {
    throw_exception();
  } catch (const Object&) {
    std::abort();
  }
  return 1;
}
