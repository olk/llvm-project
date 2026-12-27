//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef TEST_SUPPORT_FIBER_STACK_H
#define TEST_SUPPORT_FIBER_STACK_H

#include <cassert>
#include <cstddef>
#include <span>
#include <sys/mman.h>

namespace support {

// Returns memory that a fiber can use as its stack. Nothing releases it.
inline std::span<std::byte> allocate_fiber_stack(std::size_t size) {
  int flags = MAP_PRIVATE | MAP_ANON;
#ifdef __OpenBSD__
  flags |= MAP_STACK; // Other memory is not allowed as a stack.
#endif
  void* const mapping = mmap(nullptr, size, PROT_READ | PROT_WRITE, flags, -1, 0);
  assert(mapping != MAP_FAILED);
  return std::span<std::byte>(static_cast<std::byte*>(mapping), size);
}

} // namespace support

#endif // TEST_SUPPORT_FIBER_STACK_H
