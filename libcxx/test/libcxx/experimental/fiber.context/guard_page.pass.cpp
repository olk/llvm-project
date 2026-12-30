//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context

// REQUIRES: linux || freebsd || netbsd || darwin
// The sanitizers have their own signal handlers.
// UNSUPPORTED: asan, hwasan, msan, tsan

// A split stack grows instead.
// ADDITIONAL_COMPILE_FLAGS: -fno-split-stack

// <experimental/fiber_context>

// The memory below a stack that the library has allocated cannot be accessed, so that an overflow ends the program.

#include <cassert>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <experimental/fiber_context>
#include <signal.h>
#include <unistd.h>
#include <utility>

using std::experimental::fiber_context;

char* volatile highest;
char* volatile lowest;
alignas(16) char signal_stack[64 * 1024];

void handle(int, siginfo_t* info, void*) {
  // The fault is right below the last buffer, and the fiber has not used much more than its stack.
  char* const address = static_cast<char*>(info->si_addr);
  const long page     = sysconf(_SC_PAGESIZE);
  const bool ok =
      address < lowest && lowest - address <= 2 * page && highest - address <= __GCC_FIBER_STACK_SIZE + 3 * page;
  _exit(ok ? 0 : 1);
}

[[gnu::noinline]] int recurse(int depth) {
  char buffer[512];
  std::memset(buffer, depth, sizeof(buffer));
  lowest = buffer;
  asm volatile("" : : "r"(buffer) : "memory");
  if (depth == 0)
    return 0;
  return recurse(depth - 1) + buffer[depth % 512];
}

int main(int, char**) {
  stack_t stack = {};
  stack.ss_sp   = signal_stack;
  stack.ss_size = sizeof(signal_stack);
  assert(sigaltstack(&stack, nullptr) == 0);

  struct sigaction action = {};
  action.sa_sigaction     = handle;
  action.sa_flags         = SA_SIGINFO | SA_ONSTACK;
  assert(sigaction(SIGSEGV, &action, nullptr) == 0);
  assert(sigaction(SIGBUS, &action, nullptr) == 0); // macOS

  // This needs more than twice the size of the stack. The stack of the second fiber is probably right below the first.
  volatile int result = 0;
  auto entry          = [&](fiber_context&& caller) {
    char local;
    highest = &local;
    result  = recurse(__GCC_FIBER_STACK_SIZE / 256);
    return std::move(caller);
  };
  fiber_context f(entry);
  fiber_context g(entry);
  f = std::move(f).resume();

  // The handler ends the program.
  return 1;
}
