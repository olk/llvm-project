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
#    include <exception>
#    include <unwind.h>

// Not every C++ ABI library declares these functions in <cxxabi.h>.
extern "C" {
void* __cxa_get_globals() noexcept;
void* __cxa_allocate_exception(size_t) noexcept;
void __cxa_free_exception(void*) noexcept;
}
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

#  if _LIBCPP_HAS_EXCEPTIONS

// The unwinding of a fiber uses an exception that is not thrown. libc++abi knows the exception class, so that it can
// handle this exception like others while handlers catch (...) are active, see libcxxabi/src/cxa_exception.h. The
// object behind the _Unwind_Exception is the address of the state of the fiber that has called unwind().
constexpr _Unwind_Exception_Class fiber_unwind_class = 0x434C4E4746494200; // CLNGFIB\0

// The unwinder calls this function for each frame and at the end of the stack.
static _Unwind_Reason_Code stop_at_end(
    int,
    _Unwind_Action actions,
    _Unwind_Exception_Class,
    _Unwind_Exception* exception,
    _Unwind_Context* context,
    void* caller) {
  if (!(actions & _UA_END_OF_STACK))
    return _URC_NO_REASON;

  // The stack of a fiber begins below its record, which still contains the state with which the fiber has started. It
  // has the initial stack pointer, one word below the record. Otherwise this is the first fiber of the thread.
  auto* const record = reinterpret_cast<__fiber_state_with_action*>(_Unwind_GetCFA(context));
  if (record->__registers_[0] != reinterpret_cast<void**>(record) - 1)
    std::terminate();

  __cxa_free_exception(exception + 1);
  *__this_thread_exception_state() = __fiber_exception_state();
  __builtin_fiber_jump(static_cast<__fiber_state_with_action*>(caller)->__registers_, record->__tagged_address());
}

// Unwinds the stack of the running fiber. The C++ ABI library also calls this function at the end of a handler
// catch (...), so that the unwinding goes on.
[[noreturn]] static void continue_unwind(_Unwind_Reason_Code, _Unwind_Exception* exception) {
  _Unwind_ForcedUnwind(exception, stop_at_end, *reinterpret_cast<void**>(exception + 1));
  // The unwinder cannot find the next frame.
  std::terminate();
}

[[noreturn]] _LIBCPP_EXPORTED_FROM_ABI __fiber_state* __unwind_running_fiber(__fiber_state_with_action* caller) {
  void** const object                = static_cast<void**>(__cxa_allocate_exception(sizeof(void*)));
  *object                            = caller;
  _Unwind_Exception* const exception = reinterpret_cast<_Unwind_Exception*>(object) - 1;
  exception->exception_class         = fiber_unwind_class;
  exception->exception_cleanup       = continue_unwind;
  continue_unwind(_URC_NO_REASON, exception);
}

#  endif // _LIBCPP_HAS_EXCEPTIONS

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
