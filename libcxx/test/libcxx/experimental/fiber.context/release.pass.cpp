//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context
// REQUIRES: linux || darwin
// XFAIL: availability-fiber-unwind-missing && !no-exceptions

// <experimental/fiber_context>

// A fiber that has ended does not need any memory. This includes what sanitizers and shadow stacks need for each fiber.

#include <cassert>
#include <cstddef>
#include <cstdio>
#include <experimental/fiber_context>
#include <unistd.h>
#include <utility>

#ifdef __APPLE__
#  include <mach/mach.h>
#endif

#include "test_macros.h"

using std::experimental::fiber_context;

// The size of the address space in MiB
std::size_t address_space() {
#ifdef __APPLE__
  mach_task_basic_info info;
  mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
  assert(task_info(mach_task_self(), MACH_TASK_BASIC_INFO, reinterpret_cast<task_info_t>(&info), &count) ==
         KERN_SUCCESS);
  return info.virtual_size / (1024 * 1024);
#else
  std::FILE* const file = std::fopen("/proc/self/statm", "r");
  assert(file != nullptr);
  unsigned long pages = 0;
  assert(std::fscanf(file, "%lu", &pages) == 1);
  std::fclose(file);
  return pages / (1024 * 1024 / static_cast<std::size_t>(sysconf(_SC_PAGESIZE)));
#endif
}

// With AddressSanitizer, the variables of this function are on another stack.
volatile int* volatile escaped;
[[gnu::noinline]] int recurse(int value, int depth) {
  volatile int counter = value + 1;
  escaped              = &counter;
  return depth > 0 ? recurse(counter, depth - 1) : counter;
}

void create_fibers(int n) {
  int started = 0, ended = 0, counter = 0;
  const auto entry = [&](fiber_context&& caller) {
    ++started;
    counter = recurse(counter, 9);
    caller  = std::move(caller).resume();
    counter = recurse(counter, 9);
    ++ended;
    return std::move(caller);
  };
  for (int i = 0; i < n; ++i) {
    started = ended = counter = 0;
    fiber_context f(entry);
    f = std::move(f).resume();
    f = std::move(f).resume();
    assert(f.empty() && started == 1 && ended == 1 && counter == 20);

#ifndef TEST_HAS_NO_EXCEPTIONS
    // A fiber that is suspended, and one that has not started
    started = ended = counter = 0;
    fiber_context g(entry), h(entry);
    g = std::move(g).resume();
    unwind(std::move(g));
    unwind(std::move(h));
    assert(started == 1 && ended == 0 && counter == 10);
#endif
  }
}

int main(int, char**) {
  create_fibers(100);
  const std::size_t before = address_space();
  create_fibers(2000);
  assert(address_space() < before + 50);

  return 0;
}
