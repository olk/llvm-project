//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context

// REQUIRES: linux
// UNSUPPORTED: no-exceptions
// The sanitizers need more address space.
// UNSUPPORTED: asan, hwasan, msan, tsan

// <experimental/fiber_context>

// explicit fiber_context(F&& entry) throws bad_alloc if it cannot allocate a stack. The stacks of fibers that have ended
// and of constructors that have thrown are released.

#include <cassert>
#include <cstdio>
#include <experimental/fiber_context>
#include <new>
#include <sys/resource.h>
#include <unistd.h>
#include <utility>
#include <vector>

using std::experimental::fiber_context;

struct ThrowingCopy {
  ThrowingCopy() = default;
  ThrowingCopy(const ThrowingCopy&) { throw 42; }
  fiber_context operator()(fiber_context&& f) const { return std::move(f); }
};

int main(int, char**) {
  auto entry = [](fiber_context&& f) { return std::move(f); };

  // Limit the address space to 32 MiB more than it is now.
  unsigned long pages = 0;
  std::FILE* file     = std::fopen("/proc/self/statm", "r");
  assert(file != nullptr && std::fscanf(file, "%lu", &pages) == 1);
  std::fclose(file);
  rlimit limit;
  assert(getrlimit(RLIMIT_AS, &limit) == 0);
  limit.rlim_cur = pages * sysconf(_SC_PAGESIZE) + 32 * 1024 * 1024;
  assert(setrlimit(RLIMIT_AS, &limit) == 0);

  // These stacks need at least 256 MiB.
  const ThrowingCopy throwing;
  for (int i = 0; i != 4096; ++i) {
    fiber_context f(entry);
    f = std::move(f).resume();
    assert(f.empty());
    try {
      fiber_context g(throwing);
      assert(false);
    } catch (int) {
    }
  }

  std::vector<fiber_context> fibers;
  fibers.reserve(4096);
  bool thrown = false;
  try {
    while (fibers.size() != 4096)
      fibers.emplace_back(entry);
  } catch (const std::bad_alloc&) {
    thrown = true;
  }
  assert(thrown && !fibers.empty());

  // The fibers can still run.
#ifdef __SPLIT_STACK__
  // They need more memory if their stacks grow.
  limit.rlim_cur = limit.rlim_max;
  assert(setrlimit(RLIMIT_AS, &limit) == 0);
#endif
  for (fiber_context& f : fibers)
    f = std::move(f).resume();

  return 0;
}
