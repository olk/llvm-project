//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include <__config>
#include <cstddef>
#include <cstdint>
#include <experimental/fiber_context>
#include <new>
#include <span>

#if _LIBCPP_HAS_FIBER_CONTEXT

#  include <sys/mman.h>
#  include <unistd.h>

#  if _LIBCPP_HAS_EXCEPTIONS
// Not every C++ ABI library declares this function in <cxxabi.h>.
extern "C" void* __cxa_get_globals() noexcept;
#  endif

_LIBCPP_BEGIN_NAMESPACE_EXPERIMENTAL
_LIBCPP_BEGIN_EXPLICIT_ABI_ANNOTATIONS
inline namespace __fiber_context_v1 {

_LIBCPP_EXPORTED_FROM_ABI __fiber_exception_state* __get_fiber_exception_state() noexcept {
#  if _LIBCPP_HAS_EXCEPTIONS
  return static_cast<__fiber_exception_state*>(__cxa_get_globals());
#  else
  // There are no exceptions, but the address identifies the thread.
  static constinit thread_local __fiber_exception_state state;
  return &state;
#  endif
}

_LIBCPP_EXPORTED_FROM_ABI span<byte> __allocate_fiber_stack(size_t size) {
  const size_t page_size = static_cast<size_t>(::sysconf(_SC_PAGESIZE));
  if (size > SIZE_MAX - 2 * page_size)
    std::__throw_bad_alloc();
  const size_t stack_size = (size + page_size - 1) & ~(page_size - 1);

  int flags = MAP_PRIVATE | MAP_ANON;
#  if defined(__linux__) || defined(__OpenBSD__)
  // On other systems, this flag creates a mapping that grows.
  flags |= MAP_STACK;
#  endif
  void* const mapping = ::mmap(nullptr, page_size + stack_size, PROT_READ | PROT_WRITE, flags, -1, 0);
  if (mapping == MAP_FAILED)
    std::__throw_bad_alloc();
  // An overflow of the stack faults in the first page.
  if (::mprotect(mapping, page_size, PROT_NONE) != 0) {
    ::munmap(mapping, page_size + stack_size);
    std::__throw_bad_alloc();
  }
  return span<byte>(static_cast<byte*>(mapping) + page_size, stack_size);
}

_LIBCPP_EXPORTED_FROM_ABI void __deallocate_fiber_stack(span<byte> stack) noexcept {
  const size_t page_size = static_cast<size_t>(::sysconf(_SC_PAGESIZE));
  ::munmap(stack.data() - page_size, page_size + stack.size());
}

} // namespace __fiber_context_v1
_LIBCPP_END_EXPLICIT_ABI_ANNOTATIONS
_LIBCPP_END_NAMESPACE_EXPERIMENTAL

#endif // _LIBCPP_HAS_FIBER_CONTEXT
