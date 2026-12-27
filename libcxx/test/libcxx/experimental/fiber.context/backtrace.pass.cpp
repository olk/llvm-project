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

// The stack of a fiber ends with a function of the library. The unwinder does not continue on another stack.

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <experimental/fiber_context>
#include <span>
#include <unwind.h>
#include <utility>

#include "fiber_stack.h"

using std::experimental::fiber_context;

const std::span<std::byte> memory = support::allocate_fiber_stack(256 * 1024);

struct Backtrace {
  int num_frames = 0;
  std::uintptr_t lowest, highest;

  bool on_stack() const {
    const std::uintptr_t begin = reinterpret_cast<std::uintptr_t>(memory.data());
    return lowest >= begin && highest <= begin + memory.size();
  }
};

_Unwind_Reason_Code add_frame(_Unwind_Context* context, void* arg) {
  Backtrace& backtrace         = *static_cast<Backtrace*>(arg);
  const std::uintptr_t address = _Unwind_GetCFA(context);
  if (backtrace.num_frames++ == 0)
    backtrace.lowest = address;
  backtrace.highest = address;
  return backtrace.num_frames < 1000 ? _URC_NO_REASON : _URC_NORMAL_STOP;
}

// Prevents that the function before it is called at the end of its caller, without a frame for the caller.
#define NO_TAIL_CALL() asm volatile("" : : : "memory")

[[gnu::noinline]] void get_backtrace(int depth, Backtrace& backtrace) {
  if (depth != 0) {
    get_backtrace(depth - 1, backtrace);
  } else {
    backtrace = Backtrace();
    _Unwind_Backtrace(add_frame, &backtrace);
  }
  NO_TAIL_CALL();
}

[[gnu::noinline]] fiber_context resume(fiber_context f, int depth) {
  if (depth == 0)
    return std::move(f).resume();
  fiber_context result = resume(std::move(f), depth - 1);
  NO_TAIL_CALL();
  return result;
}

int main(int, char**) {
  Backtrace backtrace;
  auto test = [&backtrace] {
    get_backtrace(0, backtrace);
    const int num_frames = backtrace.num_frames;
    assert(num_frames < 20);
#ifndef __SPLIT_STACK__ // Functions can run on another segment of a split stack.
    assert(backtrace.on_stack());
#endif
    get_backtrace(10, backtrace);
    assert(backtrace.num_frames == num_frames + 10);
#ifndef __SPLIT_STACK__
    assert(backtrace.on_stack());
#endif
    return num_frames;
  };
  fiber_context f(
      [&](fiber_context&& caller) {
        const int num_frames = test();
        caller               = std::move(caller).resume();
        // The function that has resumed this fiber does not matter.
        assert(test() == num_frames);
        return std::move(caller);
      },
      memory,
      [](std::span<std::byte>) {});
  f = resume(std::move(f), 0);
  f = resume(std::move(f), 20);
  assert(f.empty());

  // The startup code of NetBSD/amd64 does not mark the end of the stack.
#if !defined(__NetBSD__) || !defined(__x86_64__)
  get_backtrace(0, backtrace);
  assert(backtrace.num_frames < 1000 && !backtrace.on_stack());
#endif

  return 0;
}
