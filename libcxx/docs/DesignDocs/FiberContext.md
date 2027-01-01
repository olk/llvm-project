# `<experimental/fiber_context>` Design

:::{contents}
:local: true
:depth: 2
:::

## Introduction

A *fiber* is a function that runs on a stack of its own, together with the functions that it calls. It can be
suspended at any point and continues there when it is resumed. The class `std::experimental::fiber_context` represents
a fiber that does not run. It is a building block for coroutines with a stack, generators and schedulers, and does not
contain a scheduler itself. The interface is that of [P0876R24](https://wg21.link/P0876R24), "fiber_context - fibers
without scheduler".

```cpp
#include <experimental/fiber_context>
#include <iostream>

using std::experimental::fiber_context;

int main() {
  int value = 0;
  fiber_context squares([&](fiber_context&& caller) {
    for (int i = 1; i <= 5; ++i) {
      value  = i * i;
      caller = std::move(caller).resume(); // Suspends this fiber.
    }
    return std::move(caller); // Ends this fiber and resumes the caller.
  });
  while ((squares = std::move(squares).resume()))
    std::cout << value << '\n';
}
```

## Availability

The header needs C++20, `-fexperimental-library` and a compiler that provides `__builtin_fiber_switch`. Clang provides
it for x86-64 and i386 on systems that use ELF, for x86-64 and arm64 on macOS (not tested on a Mac, see
[below](#unwinder)), for AArch64 GNU/Linux, for RISC-V 64-bit GNU/Linux, for LoongArch 64-bit GNU/Linux, for s390x
GNU/Linux, for 64-bit PowerPC GNU/Linux, for MIPS GNU/Linux with the o32 and n64 ABI and for 64-bit SPARC GNU/Linux (all
tested in QEMU), see the
[Clang documentation](https://clang.llvm.org/docs/LanguageExtensions.html#fiber-builtins). In all other cases the header
can be included, but does not declare anything. The macro `__cpp_lib_experimental_fiber_context` is defined if the
header provides the class.

As for all experimental features, there is no guarantee that the API or the ABI stays the same.

## Implementation-defined behavior

- `fiber_context(F&& entry)` allocates a stack with `mmap`. The operating system provides the memory when the fiber
  uses it. The page below the stack cannot be accessed, so that an overflow ends the program.
- The size of these stacks is 256 KiB on 64-bit PowerPC, where a page can have 64 KiB, 128 KiB on other 64-bit targets
  and 64 KiB on 32-bit targets, in addition to the size of the entry function object. The compiler option
  `-ffiber-stack-size=` changes it for the fibers that are created in a translation unit.
- `fiber_context(F&& entry, span<byte> stack, D&& deleter)` accepts any alignment of `stack`. It throws
  `std::length_error` if there are less than 24 KiB on 64-bit PowerPC, 16 KiB on AArch64, RISC-V 64-bit, LoongArch
  64-bit, s390x, MIPS n64 and 64-bit SPARC, 12 KiB on MIPS o32 and other 64-bit targets or 8 KiB on other 32-bit
  targets, in addition to the entry function object, the deleter and about 150 bytes for the state of the fiber. An
  exception needs up to 6 KiB (3 KiB on 32-bit targets, 8 KiB on x86-64 macOS) of this memory; on AArch64, unwinding a
  fiber takes up to 9.4 KiB with LLVM's libunwind, on RISC-V 64-bit up to 10 KiB (8.5 KiB in Clang code, 9.8 KiB in GCC
  code), on LoongArch 64-bit up to 8 KiB with LLVM's libunwind, on s390x up to 9 KiB with LLVM's libunwind, on 64-bit
  PowerPC up to 15.6 KiB with LLVM's libunwind (13.6 KiB in Clang code) and up to 10 KiB with libgcc, on MIPS n64 up to
  10.7 KiB with libgcc (10.1 KiB in Clang code) and up to 8.4 KiB with LLVM's libunwind, on MIPS o32 up to 6.7 KiB, and
  on 64-bit SPARC up to 9.2 KiB with libgcc (8.9 KiB in Clang code) and up to 7.7 KiB with LLVM's libunwind. Nothing
  detects an overflow of such a stack. OpenBSD only allows memory that has been mapped with `MAP_STACK`.
- The deleter is called by the fiber that runs next, so that it can release the stack.
- If a constructor throws an exception, the stack still belongs to the caller, and the deleter has neither been called
  nor moved from.

The fibers of a thread share everything that belongs to the thread: variables with thread storage duration, the signal
mask and the floating-point environment, for example the rounding mode. A fiber that changes the rounding mode has to
restore it before it resumes another fiber. Signal handlers run on the stack of the running fiber unless they have an
alternate signal stack.

## Extension: `unwind()`

A program has to end each fiber before it destroys the last object for it, because the destructor of a `fiber_context`
that is not empty calls `std::terminate`. For a fiber that is suspended in the middle of a function, this usually
needs an exception. The function

```cpp
void std::experimental::unwind(fiber_context&& f);
```

ends a fiber without an exception, like the cancellation of a thread. It destroys the objects on the stack of the
fiber, then its entry function, and releases the stack. If the fiber has not started, only the last two are done. The
function returns when this is finished.

Handlers for a type are not entered. Handlers `catch (...)` are, but the fiber never continues behind them:

| What the handler does | What happens |
| --- | --- |
| It ends, returns from the function or rethrows. | The unwinding goes on. An outer `catch (...)` is entered, too. |
| It rethrows and catches again in a nested `catch (...)`. | It continues behind the nested handler. The unwinding goes on when the outer one ends. |
| It throws an exception and catches it itself. | It continues. The unwinding goes on when it ends. |
| It throws an exception that nothing catches. | The exception is destroyed, and the unwinding goes on. |
| It throws an exception that a handler further out would catch. | `std::terminate` is called. |
| It resumes another fiber. | It continues when the fiber is resumed. The unwinding goes on when it ends. |

`std::terminate` is also called if the unwinding would leave a `noexcept` function, if the object represents the first
fiber of a thread, and if a handler of a fiber that is unwound resumes another fiber which unwinds the first one
again. In the handlers and destructors, `std::current_exception()` is null and `std::uncaught_exceptions()` does not
count the unwinding.

The function is not declared with `-fno-exceptions`. It needs the libc++abi of the same release. Other C++ ABI
libraries support fewer cases:

- With an older libc++abi, for example the one that is a part of macOS, `std::terminate` is called if the unwinding
  enters a handler `catch (...)` while the fiber handles another exception. If libc++ is built with availability
  annotations, `unwind` is therefore unavailable for a deployment target without this release.
- With libstdc++, `std::terminate` is called in more cases, for example if the fiber is suspended in a handler.
- libcxxrt, the library of FreeBSD, does not enter handlers `catch (...)`, and the unwinding goes on behind `noexcept`
  functions. If the fiber is suspended in a `try` block with such a handler or in a `noexcept` function, the objects of
  this function are not destroyed.

Do not compile functions that have a handler `catch (...)` with `-fassume-nothrow-exception-dtor` if such a fiber can run
them. The unwinding goes on at the end of the handler, but this option tells the compiler that nothing leaves a handler
there. The objects of that function are then not destroyed.

## Implementation

A `fiber_context` contains a pointer to a `__fiber_state`. This object has the registers for `__builtin_fiber_switch`
and a pointer that identifies the thread that owns the fiber. If a fiber suspends itself, its state is a local
variable of `resume` or `resume_with`. The state of a fiber that has not started is at the end of its stack, as the
first part of a `__fiber_record`, which also contains the entry function and the deleter.

A switch passes the address of the state of the previous fiber to the fiber that is resumed. If the lowest bit is set,
the state also has a pointer to a function, which the resumed fiber calls first:

- `resume` does not need a function. The fiber gets an object for the previous fiber.
- For `resume_with`, the function calls the function object that was given to `resume_with`.
- If the previous fiber has ended, the function releases the stack.
- For `unwind`, the function unwinds the stack of the resumed fiber with `_Unwind_ForcedUnwind`. At the end of the
  stack, it resumes the fiber that waits in `unwind`.

The compiler inlines all of this. It saves only the registers whose values are needed later, because
`__builtin_fiber_switch` is a call that does not preserve registers.

On AArch64, the code saves `sp`, `x29`, the continuation address and `x19` in `state[0]`, `state[1]`, `state[2]` and
`state[3]`, and the guarded-control-stack token in `state[5]`. `state[4]` is unused. Before a switch or jump it calls
`__arm_za_disable` through a weak, null-checked reference, so that a thread with dormant SME ZA state does not carry it
into the other fiber; GCC 14's libgcc and compiler-rt builtins with SME support provide the function. On macOS, only
compiler-rt has it, and it needs a processor with SME, so that the compiler only calls it in code that is compiled for
SME. There, the library itself saves ZA before a switch if the processor has SME, which it checks at run time. A program
does not have to be compiled for SME to use ZA in several fibers. The back end rejects a switch in a function with
streaming interface or body or with ZA state, whereas GCC allows it in functions with ZA state. Functions with the
streaming-compatible interface are allowed.

On RISC-V 64-bit, the code saves `sp`, `s0`, the continuation address and `s1` in `state[0]`, `state[1]`, `state[2]`
and `state[3]`; `state[4]` and `state[5]` are unused. GCC ignores `state[3]`, so fibers created by Clang and GCC can
resume each other in both directions. The back end rejects a switch with a shadow stack (the software shadow call stack
or the hardware shadow stack of Zicfiss), in a function with matrix state, or when a register that the sequence uses is
reserved. A jump uses `t2` (`x7`), which needs no landing pad with Zicfiss.

On LoongArch 64-bit, the code saves `sp`, `fp` (`r22`), the continuation address and the base pointer `s8` (`r31`) in
`state[0]`, `state[1]`, `state[2]` and `state[3]`; `state[4]` and `state[5]` are unused. The switch preserves only
`fp` and `s8`, so other registers are saved on the stack of the fiber. GCC ignores `state[3]`, so fibers created by
Clang and GCC can resume each other in both directions. LoongArch 32-bit is rejected.

On s390x, the code saves `r15`, `r11`, the continuation address, `r12` and `r13` in `state[0]` to `state[4]`;
`state[5]` is unused. The switch preserves only `r11` to `r13` and `r15`, so other registers are saved on the stack of
the fiber. A new fiber starts with `r15` 160 bytes below the stack top (the ABI register save area) and a null word
there; GCC stores the same words, so fibers created by Clang and GCC can resume each other in both directions.
`-fsplit-stack` is not supported yet.

On 64-bit PowerPC, the code saves `r1`, `r31`, the continuation address, the TOC pointer `r2` and the base pointer
`r30` in `state[0]` to `state[4]`; `state[5]` is unused. The switch preserves only these registers, so other registers
are saved on the stack of the fiber; code that is compiled without AltiVec does not save `v20` to `v31`. GCC stores the
same words, but `r30` only with `-mminimal-toc`, so fibers created by Clang and GCC can resume each other in both
directions. A new fiber starts with `r1` 32 bytes (ELFv2) or 112 bytes (ELFv1) below the stack top, because a function
saves registers in the frame of its caller. The unwinder reports the address of this frame as the end of the stack, and
`unwind` adds its size. AIX, 32-bit PowerPC and `-fsplit-stack` are not supported.

On MIPS, the code saves `$29`, `$30`, the continuation address, the global pointer `$28` and the base pointer `$23` in
`state[0]` to `state[4]`; `state[5]` is unused. The switch preserves only these registers, so other registers are saved
on the stack of the fiber. GCC stores the same words except `state[4]`, so fibers created by Clang and GCC can resume
each other in both directions. With the o32 ABI, a new fiber starts with `$29` 16 bytes below the stack top, because a
function can store its arguments in the frame of its caller. The unwinder reports this address as the end of the stack,
and `unwind` adds the 16 bytes. The n32 ABI and `-fsplit-stack` are not supported. MIPS16 and microMIPS code cannot
switch between fibers, and the header does not declare anything in a file that is compiled with `-mips16` or
`-mmicromips`. A function with the attribute `mips16` or `micromips` can call functions that switch, for example
`resume`, because they are not inlined into it.

On 64-bit SPARC, the code saves `%sp`, `%fp`, the continuation address and the return address `%i7` in `state[0]` to
`state[3]`; `state[4]` and `state[5]` are unused. The switch preserves only these registers, so other registers, also
the local and in registers of the register window, are saved on the stack of the fiber. Before the switch, `flushw`
writes the register windows of the calling functions to the stack that is left. The processor reads them back when these
functions return, which takes a trap for each of them. GCC stores the same words, so fibers created by Clang and GCC can
resume each other in both directions. A new fiber starts with a frame of 176 bytes at the top of the stack, in which the
processor saves a register window and the first function can store its arguments. The unwinder reports the address of
this frame as the end of the stack, and `unwind` adds its size. 32-bit SPARC and `-fsplit-stack` are not supported.

Each fiber has its own caught and uncaught exceptions, but the C++ ABI library only knows those of the running thread
(`__cxa_eh_globals`). They are exchanged only if there are any when a fiber suspends itself. The address of this
object also identifies the thread, and the header keeps it in a variable with thread storage duration.

Other standard libraries define `std::experimental::fiber_context`, too. The class is therefore in an inline namespace
of its own.

### Sanitizers

AddressSanitizer, HardwareAddressSanitizer, MemorySanitizer and ThreadSanitizer have functions that have to be called
when another stack is used. The header calls them if the translation unit is compiled with one of the sanitizers. The
state of a fiber then has more members, so that the class is in another inline namespace. A program that passes a
`fiber_context` between functions with and without a sanitizer cannot be linked.

On AArch64, RISC-V 64-bit, LoongArch 64-bit, s390x, 64-bit PowerPC, MIPS and 64-bit SPARC, the sanitizer tests and
`library_stack.pass.cpp` were not run on hardware or in a system emulator; QEMU user-mode does not support the stack
limit check (it ignores `RLIMIT_AS`). They need hardware or a full-system emulator. The sanitizer tests were not run on
macOS either.

### Shadow stacks

If an x86-64 Linux program runs with a shadow stack, each fiber needs a shadow stack, too. A constructor in code that
is compiled with `-fcf-protection=return` or `-fcf-protection=full` allocates one with the system call
`map_shadow_stack`. It is as large as the stack of the fiber. The kernel provides the memory when the fiber uses it.
LLVM's libunwind has to be built with `LIBUNWIND_ENABLE_CET=ON`.

On AArch64 GNU/Linux, guarded control stacks (GCS) are handled in the same way. A translation unit compiled with
`-mbranch-protection=gcs` defines `__ARM_FEATURE_GCS_DEFAULT`. At run time, the code checks with `CHKFEAT`
(`hint #40`) whether GCS is enabled; if it is, the constructor allocates a shadow stack with `map_shadow_stack` and
`SHADOW_STACK_SET_TOKEN`, and stores its restore token in `state[5]`. The switch saves and restores the token with
`GCSSS1` and `GCSSS2`. The `__shadow_stack_` member is always present on AArch64 Linux, so the layout does not depend
on compile options. LLVM's libunwind has to be built with `LIBUNWIND_ENABLE_GCS=ON`. QEMU user-mode emulates the
instructions but does not write-protect shadow stacks; the test with an enabled GCS and a negative control without the
token were run in QEMU.

On RISC-V, hardware shadow stacks (Zicfiss) are not supported: Clang does not provide the builtins with
`-fcf-protection=return`, and the back end rejects a switch in a function with the hardware or software shadow stack.
QEMU user-mode does not enforce landing pads (Zicfilp); the jump uses `t2` (`x7`), which needs none, and the assembly
was checked instead. Clang does not implement hardware shadow stacks for LoongArch.

### Split stacks

With `-fsplit-stack`, the stack of a fiber grows, also if the program provides it. The sizes above are those of the
first segment. libgcc stores the segments for each thread, so that a switch also has to exchange this information.
This takes about 20 ns. The class is in another inline namespace, like for the sanitizers. If the program runs with a
shadow stack, that of a fiber has at least 8 MiB, because it cannot grow. AddressSanitizer does not know the segments of
a stack, so that it can report errors that do not exist after a fiber has ended.

Clang supports `-fsplit-stack` on GNU/Linux for x86-64, i386 and AArch64. On AArch64, programs need the libgcc of the
[fork of GCC](https://github.com/olk/gcc). On all other targets, fibers always use fixed stacks.

### Unwinder

`unwind` calls `_Unwind_ForcedUnwind`. This has to be the unwinder that the C++ ABI library uses. A program that is
linked with `-static-libgcc` and a shared libc++abi can contain two unwinders, and `unwind` then ends it. On macOS,
programs use the unwinder of the system, so build libc++abi with `LIBCXXABI_USE_LLVM_UNWINDER=OFF`, as
`libcxx/cmake/caches/Apple.cmake` does.

The macOS ports were not tested on a Mac. The one for x86-64 was tested in [Darling](https://www.darlinghq.org), which
runs programs for macOS on Linux, and the one for arm64 in QEMU with a loader that runs programs for macOS with the C
library of Linux and with LLVM's libunwind. Both were tested at `-O0` and `-O2`; the cross-project tests were also run
with `-fomit-frame-pointer` and with `-fcf-protection=full` on x86-64 or `-mbranch-protection=standard` on arm64. The
test with exceptions was only run with `-mbranch-protection=bti`: the unwind information for macOS does not say that a
return address is signed. A Mac does not sign addresses in arm64 programs, but QEMU does, so that exceptions fail there
with `standard`, also without fibers.

The AArch64 port was tested in QEMU with both unwinders, at `-O0` and `-O2`, and with and without
`-mbranch-protection=standard`.

The RISC-V 64-bit port was tested in QEMU with both unwinders, at `-O0` and `-O2`, and with `-fPIC`, `rv64gcv` and
`-fcf-protection=branch`.

The LoongArch 64-bit port was tested in QEMU with both unwinders, at `-O0` and `-O2`; the cross-project tests were also
run with `-fPIC`, `-mlsx`, `-mlasx` and `-fno-omit-frame-pointer`.

The s390x port was tested in QEMU with both unwinders, at `-O0` and `-O2`; the cross-project tests were also run with
`-fPIC`, `-march=z13`, `-march=z14`, `-mbackchain` and `-fno-omit-frame-pointer`.

The 64-bit PowerPC port was tested in QEMU for little-endian (ELFv2) and big-endian (ELFv1) systems with both unwinders,
at `-O0` and `-O2`; the cross-project tests were also run with `-fPIC`, `-mcpu=power9`, `-mcpu=power10`,
`-mrop-protect`, `-mcmodel=large` and `-fno-omit-frame-pointer`. A function with a switch saves all call-saved
registers. Released versions of LLVM's libunwind do not restore the fields `cr2` to `cr4` of the condition register with
ELFv1 and the floating-point registers with ELFv2, so use the libunwind of the same release.

The MIPS port was tested in QEMU for Release 2 (little-endian and big-endian) and Release 6 (little-endian) with the o32
and n64 ABI and both unwinders, at `-O0` and `-O2`; the cross-project tests were also run with code for MIPS I to III
and with `-fPIC`, `-fno-pic`, `-fno-omit-frame-pointer`, `-mfp32`, `-mfpxx`, `-mfp64`, `-mmsa`, `-mxgot` and
`-mindirect-jump=hazard`. Programs with soft float were not run. A function with a switch saves all call-saved
registers. Released versions of LLVM's libunwind do not restore all floating-point registers on MIPS, and with the n64
ABI, released versions of Clang write wrong unwind information for them, so use Clang and libunwind of the same release.

The 64-bit SPARC port was tested in QEMU with both unwinders, at `-O0`, `-O3` and `-Os`; the cross-project tests were
run at `-O0` and `-O2`, also with `-fPIC`, `-fno-omit-frame-pointer`, `-static`, `-mcmodel=medany`, `-mcpu=ultrasparc`,
`-mcpu=ultrasparc3` and `-mcpu=niagara4`. The programs were linked with GNU ld. On SPARC GNU/Linux, lld needs the option
`--allow-shlib-undefined` and cannot link static programs, also without fibers.
