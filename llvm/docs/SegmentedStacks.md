# Segmented Stacks in LLVM

## Introduction

Segmented stack allows stack space to be allocated incrementally than as a
monolithic chunk (of some worst case size) at thread initialization. This is
done by allocating stack blocks (henceforth called *stacklets*) and linking them
into a doubly linked list. The function prologue is responsible for checking if
the current stacklet has enough space for the function to execute; and if not,
call into the libgcc runtime to allocate more stack space. Segmented stacks are
enabled with the `"split-stack"` attribute on LLVM functions.

The runtime functionality is [already there in libgcc](http://gcc.gnu.org/wiki/SplitStacks).

LLVM supports segmented stacks on x86-64, i386 and AArch64 Linux with glibc. The
runtime for AArch64 is not in the `libgcc` of GCC, but in that of a
[fork of GCC](https://github.com/olk/gcc). The X86 backend can also emit the
stack check for some other operating systems, and the ARM backend for Linux and
Android, but there is no runtime for them in libgcc. All other targets report an
error for a function with the attribute.

The next sections describe the code for x86. For the differences on AArch64, see
[below](#aarch64).

## Implementation Details

(allocating stacklets)=

### Allocating Stacklets

As mentioned above, the function prologue checks if the current stacklet has
enough space. The current approach is to use a slot in the TCB to store the
current stack limit (minus the amount of space needed to allocate a new block) -
this slot's offset is again dictated by `libgcc`. The generated
assembly looks like this on x86-64:

```text
  leaq     -312(%rsp), %r11
  cmpq     %fs:112, %r11
  jbe      .LBB0_1
.LBB0_2:
  # Usual prologue continues here
  ...

.LBB0_1:
  # More stack space needs to be allocated
  movl     $312, %r10d  # The amount of space needed
  movl     $0, %r11d    # The total size of arguments passed on stack
  callq    __morestack
  retq                  # The reason for this extra return is explained below
  jmp      .LBB0_2
```

The amount of space is the most that the function can use. It includes the
padding that aligns the frame, and the stack arguments of the functions that it
calls. There are always at least 256 bytes below the stack limit, so a function
that needs less compares the stack pointer itself.

The size of function arguments on the stack needs to be passed to
`__morestack` (this function is implemented in `libgcc`) since that number
of bytes has to be copied from the previous stacklet to the current one. This is
so that SP (and FP) relative addressing of function arguments work as expected.

The unusual `ret` is needed to have the function which made a call to
`__morestack` return correctly. `__morestack`, instead of returning, calls
into `.LBB0_2`. This is possible since both, the size of the `ret`
instruction and the PC of call to `__morestack` are known. When the function
body returns, control is transferred back to `__morestack`. `__morestack`
then de-allocates the new stacklet, restores the correct SP value, and does a
second return, which returns control to the correct caller. If the function pops
its arguments on i386, this return pops them, too.

### Variadic Functions

The size of variadic arguments is unknown, so `__morestack` cannot copy them.
The prologue passes their address to the function in R10 (x86-64) or ECX (i386):

```text
  cmpq     %fs:112, %rsp
  leaq     8(%rsp), %r10       # Above the return address
  jbe      .LBB0_1
.LBB0_2:
  # Usual prologue continues here
  ...

.LBB0_1:
  ...
  callq    __morestack
  retq
  leaq     24(%rbp), %r11      # %rbp is the frame pointer of __morestack
  movq     %r11, %r10
  jmp      .LBB0_2
```

The first instruction behind the `retq` is part of the ABI of `libgcc`, which
recognizes variadic functions by it. With indirect branch tracking, an `endbr64`
precedes it, because `__morestack` enters the function with an indirect call.

A function that forwards its variadic arguments with a `musttail` call cannot
run on another stacklet at all. It has no stack check and may use at most 255
bytes of stack.

### Variable Sized Allocas

The section on {ref}`allocating stacklets <allocating stacklets>` automatically assumes that every stack
frame will be of fixed size. However, LLVM allows the use of the `llvm.alloca`
intrinsic to allocate dynamically sized blocks of memory on the stack. When
faced with such a variable-sized alloca, code is generated to:

- Check if the current stacklet has enough space, also for the stack arguments
  of later calls. If yes, just bump the SP, like in the normal case.
- If not, generate a call to `libgcc`, which allocates the memory from the
  heap.

The memory allocated from the heap is linked into a list in the current
stacklet, and freed along with the same. This prevents a memory leak.

### Calling Code Without a Stack Check

Code that was compiled without segmented stacks does not check the stack limit.
`libgcc` keeps some space below the limit for it. In current versions of GCC,
these are 3584 bytes on x86-64 and 1024 bytes on i386. This is not enough for
many functions of the C library, for example.

The linker therefore looks for functions with a stack check that directly call
other code. LLVM emits an empty section `.note.GNU-split-stack` into every
object with stack checks, and calls into other objects count as calls of other
code. The linker makes the check ask for 1 MiB more, and redirects the call of
`__morestack` to `__morestack_non_split`, which looks for the same amount.

lld does this for x86-64, i386, AArch64 and PowerPC64. gold does it, too, but
only if the function begins with the check. GNU ld does not adjust any code. The
option `--split-stack-adjust-size` changes the size. For lld, calls of ifuncs
from other objects also count, and in a shared library those of functions that
no input file defines.

lld recognizes the check at the start of the function, or behind an `endbr64`,
the call of `__fentry__`, NOPs, or an XRay sled. It reports an error if a
function calls `__morestack` but begins with other instructions or has no
symbol. An object that also contains functions without a stack check has a
section `.note.GNU-no-split-stack`. An undefined symbol in a shared library can
also be a variable, so lld does not report an error if only such a symbol needs
more stack.

`__morestack_non_split` does not allocate a new stacklet if there is enough
space, except for variadic functions. With indirect branch tracking, an
`endbr64` precedes the `leaq` by which it recognizes them. Current versions of
`libgcc` do not expect this, and the function would read its arguments from a
wrong address. lld reports an error in this case, but gold does not. lld accepts
the function if `__morestack_non_split` skips the `endbr64`, which lld concludes
from a comparison with this instruction in its code.

With a shadow stack, `__morestack_non_split` cannot change its return address to
skip the `ret`. An exception that leaves a stacklet must also remove the return
address of `__morestack` from the shadow stack. Current versions of `libgcc` do
neither, but are marked as compatible with shadow stacks. lld ignores this mark
unless `__morestack_non_split` reads the shadow stack pointer with `rdssp`. The
program is then not marked either and runs without a shadow stack.
`-z cet-report` reports the reason.

### AArch64

On AArch64, the stack limit is 8 bytes behind the address in TPIDR_EL0, and
`libgcc` keeps 9216 bytes below it. The generated assembly looks like this:

```text
  mrs      x16, TPIDR_EL0
  sub      x10, sp, #336       # The lowest address that the function needs
  ldr      x16, [x16, #8]
  cmp      x10, x16
  b.lo     .LBB0_2
.LBB0_1:
  # Usual prologue continues here
  ...

.LBB0_2:
  # More stack space needs to be allocated
  mov      w11, #0             # The total size of arguments passed on stack
  adr      x12, .Lmorestack_resume0
  b        __morestack
.Lmorestack_resume0:
  b        .LBB0_1
```

The function branches to `__morestack`, because a call would overwrite its
return address in X30. `__morestack` switches to another stacklet and calls the
address in X12. When the function returns, `__morestack` switches back and
returns to the caller. With branch target enforcement, the code at the address
in X12 begins with a `bti c`. The return address is signed after the check,
because the signature depends on the stack pointer.

Variadic functions copy the stack pointer to X9 before the comparison. They find
their variadic arguments through this register, which `__morestack` preserves.

All functions calculate X10, also those that need little stack, because the
linker changes the size there if the function calls code without a stack check.
GCC omits this calculation in functions with a small frame. lld replaces the
comparison in them, so that they always branch to `__morestack_non_split`. lld
also does this if the changed size does not fit into the instruction. `libgcc`
has no `__morestack_non_split` for AArch64, so lld creates this function. It
continues at the address in X12 if the current stacklet has enough space for
1 MiB more, and branches to `__morestack` otherwise. It has no unwind
information, so a debugger that stops in it cannot show the callers.

GCC also omits the check in a function without a frame that ends with a jump to
another function. If that one has no stack check, lld handles the calls of the
first function like calls of ordinary code, except for calls through a pointer
or an ifunc.

## Limitations

- An indirect call gets no additional space. The same holds for a call within an
  object file if the callee has no stack check. Full LTO puts all code into one
  object file, so all of it should have stack checks.
- A function without a stack check that is called with little space left
  overflows the stack. This includes functions in assembly, and `naked`
  functions.
- The backends report an error for functions that `__morestack` cannot call,
  because they pass arguments or return values in registers that it changes.
  This concerns some calling conventions, functions with many register arguments
  on i386, and functions on AArch64 with SVE registers as arguments, with a
  streaming interface, or that share ZA or ZT0 with their callers. On AArch64,
  speculative load hardening and the shadow call stack are errors, too, because
  they need such registers.
- On x86, there is no support for the large code model.
- On x86, a dynamic alloca gets no probes, so stack clash protection does not
  work for it in threads that do not use segmented stacks. Their stack limit is
  0, so the check always succeeds, and the memory can lie beyond the guard page.
- The linker does not adjust the check of a dynamic alloca. Code without a stack
  check that is called afterwards can have only the space below the limit.
- In a static program, glibc 2.43 and older versions call the resolvers of
  ifuncs before they have set the thread pointer, which the check needs. The
  resolvers and the functions that they call must not have the attribute.
- A shadow stack does not grow. On x86-64, the kernel makes it as large as the
  stack with which the thread was created. For a context of `makecontext`, glibc
  only uses about 1/32 of the stack size.
- A `longjmp` out of a stacklet does not restore the stack limit. Exceptions do,
  but current versions of `libgcc` can set a wrong limit afterwards, so that the
  stack overflows instead of growing. This happens if the exception is caught on
  the initial stack of a thread, which with lld is only possible in code without
  stack checks. On x86-64, it can also happen if the first function on a stacklet
  has a very small frame.
- On x86, the unwind information of the instructions between the call of
  `__morestack` and the prologue is not correct
  ([issue 42350](https://github.com/llvm/llvm-project/issues/42350)).
- JIT-compiled code is not supported.
- lld rejects relocatable links (`-r`) of objects with stack checks.
- Sanitizers are not tested together with segmented stacks.
- On i386, 1024 bytes are not enough for the unwinder and for some functions of
  recent versions of glibc that the runtime calls. Exceptions can fail without a
  linker that adjusts the code, and shared libraries can fail with any linker.
  This needs a `libgcc` that keeps more space.
