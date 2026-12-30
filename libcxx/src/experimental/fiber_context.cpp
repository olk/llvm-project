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
#    ifdef __APPLE__
#      include <dlfcn.h>
#    endif

// Not every C++ ABI library declares these functions in <cxxabi.h>.
extern "C" {
void* __cxa_get_globals() noexcept;
void* __cxa_allocate_exception(size_t) noexcept;
void __cxa_free_exception(void*) noexcept;

#    ifndef __APPLE__
// This function exists if the program uses AddressSanitizer.
[[gnu::weak]] void __asan_handle_no_return();
#    endif
}
#  endif

#  if _LIBCPP_FIBER_HAS_SHADOW_STACK
#    include <sys/syscall.h>
#    ifndef SYS_map_shadow_stack
#      define SYS_map_shadow_stack 453
#    endif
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
// handle this exception like others while handlers catch (...) are active, see libcxxabi/src/cxa_exception.h.
constexpr _Unwind_Exception_Class fiber_unwind_class = 0x434C4E4746494200; // CLNGFIB\0

// The exception object, which is behind the _Unwind_Exception
struct end_function {
  void (*function)(void*, void*);
  void* arg;
};

static _Unwind_Exception* unwind_header(end_function* object) {
  return reinterpret_cast<_Unwind_Exception*>(object) - 1;
}

static end_function* exception_object(_Unwind_Exception* exception) {
  return reinterpret_cast<end_function*>(exception + 1);
}

// At the end of the stack, the unwinder reports the stack pointer with which the first function has been called. The
// 64-bit PowerPC ABIs and the O32 ABI of MIPS reserve memory above it, in which that function saves registers and
// arguments. __builtin_fiber_init() leaves this space at the end of the stack.
#    if defined(__powerpc64__) && _CALL_ELF == 2
constexpr uintptr_t caller_save_area = 32;
#    elif defined(__powerpc64__)
constexpr uintptr_t caller_save_area = 112;
#    elif defined(__mips__) && defined(_ABIO32) && _MIPS_SIM == _ABIO32
constexpr uintptr_t caller_save_area = 16;
#    else
constexpr uintptr_t caller_save_area = 0;
#    endif

// The unwinder calls this function for each frame and at the end of the stack.
static _Unwind_Reason_Code stop_at_end(
    int,
    _Unwind_Action actions,
    _Unwind_Exception_Class,
    _Unwind_Exception* exception,
    _Unwind_Context* context,
    void*) {
  if (!(actions & _UA_END_OF_STACK))
    return _URC_NO_REASON;
  void* const stack_end  = reinterpret_cast<void*>(_Unwind_GetCFA(context) + caller_save_area);
  const end_function end = *exception_object(exception);
  __cxa_free_exception(exception_object(exception));
  end.function(stack_end, end.arg);
  std::terminate(); // unreachable
}

// Unwinds the stack of the running fiber. The C++ ABI library also calls this function at the end of a handler
// catch (...), so that the unwinding goes on.
[[noreturn]] static void continue_unwind(_Unwind_Reason_Code, _Unwind_Exception* exception) {
#    ifdef __APPLE__
  // The linker rejects a weak reference to a function that no library defines.
  static const auto __asan_handle_no_return =
      reinterpret_cast<void (*)()>(::dlsym(RTLD_DEFAULT, "__asan_handle_no_return"));
#    endif
  // AddressSanitizer does not see that the current frames are left.
  if (__asan_handle_no_return != nullptr)
    __asan_handle_no_return();
  _Unwind_ForcedUnwind(exception, stop_at_end, nullptr);
  // The unwinder cannot find the next frame.
  std::terminate();
}

[[noreturn]] _LIBCPP_EXPORTED_FROM_ABI void __unwind_fiber_stack(void (*at_end)(void*, void*), void* arg) {
  auto* const object                 = static_cast<end_function*>(__cxa_allocate_exception(sizeof(end_function)));
  *object                            = {at_end, arg};
  _Unwind_Exception* const exception = unwind_header(object);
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

#  if _LIBCPP_FIBER_HAS_SHADOW_STACK
#    if defined(__x86_64__)
[[gnu::target("shstk")]]
#    endif
_LIBCPP_EXPORTED_FROM_ABI void* __allocate_fiber_shadow_stack(size_t size, void*& token) {
#    if defined(__x86_64__)
  // The instruction does nothing if there is no shadow stack.
  if (__builtin_ia32_rdsspq(0) == 0)
    return nullptr;
#    else
  // CHKFEAT clears the bit of a feature that is enabled. A hint instruction
  // on a processor without guarded control stacks leaves the bit set.
  register unsigned long __features __asm__("x16") = 1;
  asm volatile("hint #40" : "+r"(__features));
  if (__features != 0)
    return nullptr;
#    endif
  const size_t page_size = static_cast<size_t>(::sysconf(_SC_PAGESIZE));
  size                   = (size + page_size - 1) & ~(page_size - 1);
  // Shadow stacks are not writable. The kernel puts a restore token on the new one.
  constexpr unsigned long set_token = 1; // SHADOW_STACK_SET_TOKEN
  const long result                 = ::syscall(SYS_map_shadow_stack, 0, size, set_token);
  if (result == -1)
    std::__throw_bad_alloc();
  token = reinterpret_cast<void*>(result + size - 8);
  return reinterpret_cast<void*>(result);
}

_LIBCPP_EXPORTED_FROM_ABI void __deallocate_fiber_shadow_stack(void* shadow_stack, size_t size) noexcept {
  const size_t page_size = static_cast<size_t>(::sysconf(_SC_PAGESIZE));
  ::munmap(shadow_stack, (size + page_size - 1) & ~(page_size - 1));
}
#  endif

} // namespace __fiber_context_v1
_LIBCPP_END_EXPLICIT_ABI_ANNOTATIONS
_LIBCPP_END_NAMESPACE_EXPERIMENTAL

#endif // _LIBCPP_HAS_FIBER_CONTEXT
