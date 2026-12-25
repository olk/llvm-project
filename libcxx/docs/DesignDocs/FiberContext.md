# `<experimental/fiber_context>` Design

:::{contents}
:local: true
:depth: 2
:::

## Introduction

A *fiber* is a function that runs on a stack of its own, together with the functions that it calls. It can be suspended
at any point and continues there when it is resumed. The class `std::experimental::fiber_context` represents a fiber
that does not run. It is a building block for coroutines with a stack, generators and schedulers, and does not contain a
scheduler itself. The interface is that of [P0876R24](https://wg21.link/P0876R24), "fiber_context - fibers without
scheduler".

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

The header needs C++20, `-fexperimental-library` and a compiler that provides `__builtin_fiber_switch`. Clang provides it
for x86-64 and i386 on systems that use ELF, see the
[Clang documentation](https://clang.llvm.org/docs/LanguageExtensions.html#fiber-builtins). In all other cases the header
can be included, but does not declare anything. The macro `__cpp_lib_experimental_fiber_context` is defined if the header
provides the class.

As for all experimental features, there is no guarantee that the API or the ABI stays the same.

## Implementation-defined behavior

- `fiber_context(F&& entry)` allocates a stack with `mmap`. The operating system provides the memory when the fiber uses
  it. The page below the stack cannot be accessed, so that an overflow ends the program.
- The size of these stacks is 128 KiB on 64-bit targets and 64 KiB on 32-bit targets, in addition to the size of the
  entry function object. The compiler option `-ffiber-stack-size=` changes it for the fibers that are created in a
  translation unit.
- `fiber_context(F&& entry, span<byte> stack, D&& deleter)` accepts any alignment of `stack`. It throws
  `std::length_error` if there are less than 8 KiB in addition to the entry function object, the deleter and about 100
  bytes for the state of the fiber. Nothing detects an overflow of such a stack.
- The deleter is called by the fiber that runs next, so that it can release the stack.
- If a constructor throws an exception, the stack still belongs to the caller, and the deleter has neither been called
  nor moved from.

The fibers of a thread share everything that belongs to the thread: variables with thread storage duration, the signal
mask and the floating-point environment, for example the rounding mode. A fiber that changes the rounding mode has to
restore it before it resumes another fiber. Signal handlers run on the stack of the running fiber unless they have an
alternate signal stack.

## Implementation

A `fiber_context` contains a pointer to a `__fiber_state`. This object has the registers for `__builtin_fiber_switch` and
a pointer that identifies the thread that owns the fiber. If a fiber suspends itself, its state is a local variable of
`resume` or `resume_with`. The state of a fiber that has not started is at the end of its stack, as the first part of a
`__fiber_record`, which also contains the entry function and the deleter.

A switch passes the address of the state of the previous fiber to the fiber that is resumed. If the lowest bit is set, the
state also has a pointer to a function, which the resumed fiber calls first:

- `resume` does not need a function. The fiber gets an object for the previous fiber.
- For `resume_with`, the function calls the function object that was given to `resume_with`.
- If the previous fiber has ended, the function releases the stack.

The compiler inlines all of this. It saves only the registers whose values are needed later, because
`__builtin_fiber_switch` is a call that does not preserve registers.

Each fiber has its own caught and uncaught exceptions, but the C++ ABI library only knows those of the running thread
(`__cxa_eh_globals`). They are exchanged only if there are any when a fiber suspends itself. The address of this object
also identifies the thread, and the header keeps it in a variable with thread storage duration.

Other standard libraries define `std::experimental::fiber_context`, too. The class is therefore in an inline namespace of
its own.
