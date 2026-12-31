# LLVM with `fiber_context`

This is a fork of LLVM. It implements the class `fiber_context` from the C++
proposal [P0876](https://github.com/olk/P0876/) in Clang and libc++.

A fiber is a function that runs on a stack of its own. It can be suspended at
any point, together with the functions that it has called, and it continues
there when it is resumed. A `fiber_context` represents a suspended fiber:
`resume()` suspends the running fiber and continues the one that the object
represents. There is no scheduler: a fiber runs until it resumes another one.

The class is `std::experimental::fiber_context` in the header
`<experimental/fiber_context>`. It needs C++20 or later:

```
clang++ -std=c++20 -stdlib=libc++ -fexperimental-library prog.cpp
```

It is available for x86-64 and i386 on systems that use ELF, such as Linux,
Android, FreeBSD, OpenBSD and NetBSD, for x86-64 and arm64 on macOS, for AArch64
GNU/Linux, for RISC-V 64-bit GNU/Linux, for LoongArch 64-bit GNU/Linux, for
s390x GNU/Linux, for 64-bit PowerPC GNU/Linux (little and big endian), and for
MIPS GNU/Linux with the o32 and n64 ABI (little and big endian). The AArch64,
RISC-V, LoongArch, s390x, PowerPC and MIPS ports were tested in QEMU only. The
macOS ports were not tested on a Mac, but on Linux: the one for x86-64 in
[Darling](https://www.darlinghq.org) and the one for arm64 in QEMU. The
[fork of GCC](https://github.com/olk/gcc) supports more processors.

## Stacks of fibers

- By default, the library allocates a stack for each fiber: 256 KiB on 64-bit
  PowerPC, 128 KiB on other 64-bit targets, 64 KiB on 32-bit targets. The option
  `-ffiber-stack-size=` sets another size. The stack only takes memory that the
  fiber uses, and an inaccessible page below it ends the program if the stack
  overflows.

- The program can provide the stack as a `std::span<std::byte>`, with a function
  that releases it after the fiber has ended. The smallest accepted stack is
  8 KiB on i386, 12 KiB on x86-64 and MIPS o32, 24 KiB on 64-bit PowerPC, and
  16 KiB on AArch64, RISC-V 64-bit, LoongArch 64-bit, s390x and MIPS n64.

- With `-fsplit-stack`, the stacks grow when they are too small, also those from
  the program. This is available on GNU/Linux for x86-64 and i386.

- As an extension, `std::experimental::unwind()` ends a suspended fiber early
  and destroys the objects on its stack.

For details, see the
[design document of libc++](libcxx/docs/DesignDocs/FiberContext.md) and
"Segmented Stacks" in the
[Clang User's Manual](clang/docs/UsersManual.md#segmented-stacks).

## Performance

The benchmark [fibonacci.cc] from the fork of GCC computes fib(n) recursively on
a fiber that serves as a generator: for each leaf of the recursion, the fiber
switches to its caller with the value, and the caller switches back. The table
compares this with a plain recursion that passes each value to a callback
function:

|  n |  values | recursion [ns/value] | generator [ns/value] | relative |
|---:|--------:|---------------------:|---------------------:|---------:|
|  2 |       2 |                 3.02 |                13.57 |     4.49 |
|  3 |       3 |                 3.34 |                12.13 |     3.63 |
|  4 |       5 |                 3.50 |                10.96 |     3.13 |
|  5 |       8 |                 3.54 |                 9.59 |     2.71 |
| 10 |      89 |                 3.75 |                 8.92 |     2.38 |
| 15 |     987 |                 3.89 |                 8.85 |     2.28 |
| 20 |   10946 |                 3.91 |                 8.80 |     2.25 |
| 25 |  121393 |                 3.91 |                 8.91 |     2.28 |
| 30 | 1346269 |                 3.91 |                 8.85 |     2.26 |

From n = 8 on, a value takes about 9 ns, including both switches. For a small n,
a fiber yields only a few values, so creating the fiber makes up more of the
time. All fibers use one stack that the program provides, so the times do not
include the allocation of a stack.

The program ran on one core of an Intel Xeon E5-2620 v4 (x86-64, up to 3.0 GHz)
under Linux 7.3.9, compiled with `-O2` by the `clang++` from this repository
(Clang 24.0.0) with libc++. Each time is the shortest of 40 runs with about 4
million values each. The program prints all n from 2 to 30. The AArch64, RISC-V,
LoongArch, s390x, PowerPC and MIPS ports were tested in QEMU; no benchmark
figures from emulation are given.

## Bugs of LLVM that this fork fixes

These bugs are in released versions of LLVM and in its main branch. All of them
concern the option `-fsplit-stack`. The first ten are in the compiler, the other
seven in the linker lld.

Unless an entry says something else, all tested versions have the bug: Clang and
lld 13 to 23 and trunk (commit [3370c2f55f03]). The tests used the packages of
Ubuntu 22.04 and apt.llvm.org, with GCC 12.3 and glibc 2.35.

- Error for variadic functions, fixed by commit [3992a2d62422]

  With `-fsplit-stack`, Clang cannot compile functions with a variable number of
  arguments ([issue 19571]).

  If a function needs a new stack segment, `__morestack` in libgcc copies its
  arguments from the old segment. It cannot do this if their number is unknown,
  so the compiler stopped with an error (`adjustForSegmentedStacks` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`). Now the variadic arguments stay
  on the old segment, and the function gets their address in a register. GCC
  does the same.

  <details>
  <summary>Test program</summary>

  ```c
  /* va.c */
  #include <stdarg.h>

  int sum(int n, ...) {
    int result = 0;
    va_list ap;
    va_start(ap, n);
    while (n-- > 0)
      result += va_arg(ap, int);
    va_end(ap);
    return result;
  }

  int main(void) {
    return sum(3, 1, 2, 3) != 6;
  }
  ```

  ```
  $ clang -fsplit-stack va.c
  fatal error: error in backend: Segmented stacks do not support vararg functions.
  clang: error: clang frontend command failed with exit code 70 (use -v to see invocation)
  ...
  ```

  </details>

- Overflow by aligned variables, fixed by commit [61182f5ca0d8]

  With `-fsplit-stack`, a function can write beyond the end of its stack segment
  if one of its variables needs a larger alignment than the stack has.

  At its start, the function checks whether the current segment has enough space
  for its frame. To align the frame, it then clears the low bits of the stack
  pointer, which can take almost as many bytes as the alignment has. The check
  does not count these bytes (`adjustForSegmentedStacks` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`). With small alignments, such as
  the 32 or 64 bytes of vectors, the reserve at the end of each segment hides
  the bug.

  <details>
  <summary>Test program</summary>

  ```c
  /* align.c */
  __attribute__((noinline)) void f(void) {
    char buf[64] __attribute__((aligned(1 << 21)));
    __asm__ volatile("movb $0, %0" : "=m"(buf[0]));
  }

  int main(void) {
    f();
  }
  ```

  ```
  $ clang -fsplit-stack align.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Overflow by large arguments, fixed by commits [61182f5ca0d8] and
  [fb0f71f23b26]

  With `-fsplit-stack`, a function that passes a large structure by value can
  write beyond the end of its stack segment. This happens if the function also
  contains a variable-length array or calls `alloca`.

  In such a function, the arguments of its calls are not part of the frame, and
  the check at the start of the function does not count them. The array has a
  check of its own, which only counts the array (`EmitLoweredSegAlloca` in
  `llvm/lib/Target/X86/X86ISelLowering.cpp`).

  <details>
  <summary>Test program</summary>

  ```c
  /* args.c */
  struct args {
    char buf[50000];
  } a;

  __attribute__((noinline)) void f(struct args b) {
    __asm__ volatile("" : : "r"(&b) : "memory");
  }

  /* Only the argument of f needs much stack. */
  __attribute__((noinline)) void g(int n) {
    char buf[n];
    __asm__ volatile("" : : "r"(buf) : "memory");
    f(a);
  }

  /* Run g on a new stack segment. */
  __attribute__((noinline)) void h(void) {
    char buf[20000];
    __asm__ volatile("" : : "r"(buf) : "memory");
    g(100);
    __asm__ volatile("" : : "r"(buf) : "memory");
  }

  int main(void) {
    h();
  }
  ```

  ```
  $ clang -fsplit-stack args.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Overflow of a segment that is used again, fixed by commit [7cf84cc853bc]

  With `-fsplit-stack`, a program can crash if a function gets large arguments
  on the stack.

  If a function needs more stack, `__morestack` uses the segment of an earlier
  call again if it is large enough for the frame of the function. It also copies
  the arguments to this segment, but does not check whether there is enough
  space for them. Clang now adds their size to the size of the frame that it
  passes to `__morestack` (`adjustForSegmentedStacks` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`).

  <details>
  <summary>Test program</summary>

  ```c
  /* segment.c */
  struct args {
    char buf[50000];
  } a;

  /* This allocates a stack segment that f uses again. */
  __attribute__((noinline)) void g(void) {
    char buf[20000];
    __asm__ volatile("" : : "r"(buf) : "memory");
  }

  __attribute__((noinline)) void f(struct args b) {
    char buf[20000];
    __asm__ volatile("" : : "r"(buf), "r"(&b) : "memory");
  }

  int main(void) {
    g();
    f(a);
  }
  ```

  ```
  $ clang -fsplit-stack segment.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Wrong alignment of variable-length arrays, fixed by commit [3e2c787b8132]

  With `-fsplit-stack`, Clang ignores the alignment of a variable-length array
  (`LowerDYNAMIC_STACKALLOC` in `llvm/lib/Target/X86/X86ISelLowering.cpp`).

  The address of the array is only a multiple of 16, both on the stack and in
  the memory from `malloc`, which the function uses if the current stack segment
  is too small.

  <details>
  <summary>Test program</summary>

  ```c
  /* vla.c */
  #include <stdio.h>

  __attribute__((noinline)) void f(int n) {
    char buf[n] __attribute__((aligned(4096)));
    char *p = buf;
    __asm__ volatile("" : "+r"(p) : : "memory");
    printf("%lu\n", (unsigned long)p % 4096);
  }

  int main(void) {
    f(100000);
  }
  ```

  ```
  $ clang -fsplit-stack vla.c
  $ ./a.out
  704
  ```

  </details>

- Crash with `-fstack-clash-protection`, fixed by commit [6564b0ebef6d]

  With `-fsplit-stack` and `-fstack-clash-protection`, a program can crash if a
  variable needs an alignment of 4096 bytes or more.

  The function then aligns the stack in a loop that accesses each page. After
  the stack check, it jumped behind this loop (`adjustForSegmentedStacks` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`). It also skipped the instructions
  in front of the loop, which save the registers of its caller.

  <details>
  <summary>Test program</summary>

  ```c
  /* clash.c */
  #include <stdio.h>

  /* Allocate a stack segment that is larger than f needs. */
  __attribute__((noinline)) void g(void) {
    char buf[100000];
    __asm__ volatile("" : : "r"(buf) : "memory");
  }

  /* Run on the segment of g, which libgcc uses again. */
  __attribute__((noinline)) void f(void) {
    char buf[20000] __attribute__((aligned(4096)));
    char *p = buf;
    __asm__ volatile("" : "+r"(p) : : "memory");
    printf("%lu\n", (unsigned long)p % 4096);
  }

  int main(void) {
    g();
    f();
  }
  ```

  ```
  $ clang -O2 -fsplit-stack -fstack-clash-protection clash.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Overwritten argument on i386, fixed by commit [546d79ce7693]

  With `-fsplit-stack`, a 32-bit function with the attribute `thiscall` can get
  a wrong first argument ([issue 243318]).

  This argument is in the register ECX. If the frame has 256 bytes or more, the
  stack check needs a register for a calculation, and it used ECX
  (`GetScratchRegister` in `llvm/lib/Target/X86/X86FrameLowering.cpp`). This
  also happens with the attribute `regparm(3)`. Such a function has no free
  register, so Clang now reports an error, as GCC does.

  <details>
  <summary>Test program</summary>

  ```c
  /* reg.c */
  #include <stdio.h>

  __attribute__((noinline, thiscall)) void f(int n) {
    char buf[300];
    __asm__ volatile("" : : "r"(buf) : "memory");
    printf("%d\n", n);
  }

  int main(void) {
    f(1);
  }
  ```

  ```
  $ clang -m32 -fsplit-stack reg.c
  $ ./a.out
  -2666336
  ```

  </details>

- Wrong stack pointer on i386, fixed by commit [425457e19fa9]

  With `-fsplit-stack`, a 32-bit program can crash after a function that returns
  a structure has run on a new stack segment.

  The caller of such a function passes the address of the structure on the
  stack, and the function removes it when it returns. If the function has run on
  a new segment, the RET instruction behind the call of `__morestack` returns to
  the caller. This instruction did not remove the address, so that the stack
  pointer of the caller was wrong by 4 bytes. The same happens with the
  arguments of functions that have the attribute `stdcall`, `fastcall` or
  `thiscall`.

  <details>
  <summary>Test program</summary>

  ```c
  /* pop.c */
  struct S {
    int a[5];
  };

  /* f runs on a new stack segment. */
  __attribute__((noinline)) struct S f(void) {
    struct S s = {{1, 2, 3, 4, 5}};
    char buf[20000];
    __asm__ volatile("" : : "r"(buf) : "memory");
    return s;
  }

  int main(void) {
    for (int i = 0; i < 1000; ++i)
      f();
  }
  ```

  ```
  $ clang -m32 -fsplit-stack pop.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Wrong values with `preserve_most`, fixed by commit [9fe22543636e]

  With `-fsplit-stack`, a call of a function with the attribute `preserve_most`
  can change variables of the caller.

  The caller expects that the function preserves nearly all registers. If the
  function runs on a new stack segment, `__morestack` changes some of them.
  Clang now reports an error for this attribute, and for other calling
  conventions that `__morestack` does not support.

  <details>
  <summary>Test program</summary>

  ```c
  /* keep.c */
  #include <stdio.h>

  /* f runs on a new stack segment. */
  __attribute__((noinline, preserve_most)) void f(void) {
    char buf[20000];
    __asm__ volatile("" : : "r"(buf) : "memory");
  }

  /* The arguments stay in their registers while f runs. */
  __attribute__((noinline)) int g(int a, int b, int c, int d) {
    f();
    return 1000 * a + 100 * b + 10 * c + d;
  }

  int main(void) {
    printf("%d\n", g(1, 2, 3, 4));
  }
  ```

  ```
  $ clang -O2 -fsplit-stack keep.c
  $ ./a.out
  1150098249
  ```

  </details>

- No effect on other targets, fixed by commits [c6e3c5beebe2] and
  [46278fb73761]

  Clang accepts `-fsplit-stack` for all targets, but only its back ends for x86
  and ARM generate the stack check. For all other targets, Clang ignores the
  option without a message, and the stack does not grow.

  Clang now reports an error for all targets except x86-64 and i386 Linux with
  glibc. Other C libraries do not reserve memory for the stack limit, and libgcc
  has no `__morestack` for ARM.

  <details>
  <summary>Test program</summary>

  ```c
  /* deep.c */
  __attribute__((noinline)) int f(int n) {
    char buf[1000];
    __asm__ volatile("" : : "r"(buf) : "memory");
    return n == 0 ? 0 : f(n - 1) + 1;
  }

  /* The recursion needs 20 MB. */
  int main(void) {
    return f(20000) != 20000;
  }
  ```

  ```
  $ clang --target=aarch64-linux-gnu -fsplit-stack deep.c
  $ qemu-aarch64 -L /usr/aarch64-linux-gnu a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Too little stack for libraries, fixed by commits [7fcf7a9a88f9] and
  [26cf96430b77]

  With `-fsplit-stack`, a program can crash if it calls a function that was
  compiled without this option, such as a function of the C library.

  Such a function does not check the stack. The linker therefore has to change
  the check of its caller, so that the caller asks for more stack. GNU ld does
  not do this, but Clang used it if it was the default linker. The function then
  only has the reserve at the end of the segment, 3584 bytes on x86-64. lld
  changes the check, but it only added 16 KiB. Now Clang uses lld for programs
  with `-fsplit-stack` unless you choose another linker, and lld adds 1 MiB,
  like gold.

  <details>
  <summary>Test program</summary>

  ```c
  /* library.c */
  #ifdef LIB

  /* The stack of this function cannot grow. */
  void f(void) {
    char buf[30000];
    __asm__ volatile("movb $0, %0" : "=m"(buf[0]));
  }

  #else

  void f(void);

  /* Call f from different places on the stack. */
  __attribute__((noinline)) void g(int n) {
    char buf[1000];
    __asm__ volatile("" : : "r"(buf) : "memory");
    f();
    if (n > 0)
      g(n - 1);
    __asm__ volatile("" : : "r"(buf) : "memory");
  }

  int main(void) {
    g(2000);
  }

  #endif
  ```

  ```
  $ clang -DLIB -c library.c -o lib.o
  $ clang -fsplit-stack library.c lib.o
  $ ./a.out
  Segmentation fault (core dumped)
  $ clang -fsplit-stack -fuse-ld=lld library.c lib.o
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Link error with `-fcf-protection=branch`, fixed by commit [98c0c736e58f]

  lld cannot link a program that is compiled with `-fsplit-stack` and
  `-fcf-protection=branch` if it calls a function of a library.

  lld only finds the stack check at the start of a function, but with this
  option, a function starts with an ENDBR instruction
  (`adjustPrologueForCrossSplitStack` in `lld/ELF/Arch/X86_64.cpp`). If the
  object file also contains a function with the attribute `no_split_stack`, lld
  reports no error. It does not change the check then, and the library can
  overflow the stack.

  The options `-fpatchable-function-entry=` ([issue 85616]), `-fxray-instrument`
  and `-mfentry` have the same effect, which a later commit ([882bf6dd95a7])
  fixes. With `-fbasic-block-sections=all`, the parts of a function are in
  different sections. lld does not change the check then either, also without an
  error. Clang now keeps functions with a stack check in one section
  ([9a8368221ec6]).

  <details>
  <summary>Test program</summary>

  ```c
  /* hello.c */
  #include <stdio.h>

  int main(void) {
    puts("hello");
  }
  ```

  ```
  $ clang -fsplit-stack -fcf-protection=branch -fuse-ld=lld hello.c
  ld.lld: error: /tmp/hello-f587c8.o:(.text): main (with -fsplit-stack) calls puts (without -fsplit-stack), but couldn't adjust its prologue
  clang: error: linker command failed with exit code 1 (use -v to see invocation)
  ```

  </details>

- Link error on i386, fixed by commit [bb41e6a88a47]

  lld cannot link 32-bit programs with `-fsplit-stack` if they call a function
  of a library, because it cannot change the stack check on i386.

  Versions 19 to 23 and trunk report an error. Versions 13 to 18 link the
  program without changing the check, so that the library can overflow the
  stack.

  <details>
  <summary>Test program</summary>

  The program is `hello.c` from "Link error with `-fcf-protection=branch`".

  ```
  $ clang -m32 -fsplit-stack -fuse-ld=lld hello.c
  ld.lld: error: target doesn't support split stacks
  ...
  ```

  </details>

- Crash of static programs with threads, fixed by commit [94c532d1da60]

  With `-fsplit-stack` and `-static`, a program that is linked with lld crashes
  when it creates a thread.

  Clang passes the option `--wrap=pthread_create` to the linker, so that the
  program calls `__wrap_pthread_create` in libgcc. In the static C library,
  `pthread_create` is a weak symbol, and lld then treats the reference to
  `__wrap_pthread_create` as weak, too (`addWrappedSymbols` in
  `lld/ELF/Driver.cpp`). For a weak reference, the linker does not add a
  function from a static library to the program, so that the program calls a
  null pointer. This also happens with `-fsanitize=address`.

  With GNU ld, such a program crashes because of a bug in libgcc, which the fork
  of GCC fixes ([898194e079e]).

  <details>
  <summary>Test program</summary>

  ```c
  /* thread.c */
  #include <pthread.h>

  void *f(void *p) {
    return p;
  }

  int main(void) {
    pthread_t t;
    pthread_create(&t, NULL, f, NULL);
    return pthread_join(t, NULL);
  }
  ```

  ```
  $ clang -fsplit-stack -static -fuse-ld=lld thread.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Crash of functions without a stack check, fixed by commit [d40720ad83b3]

  If a program is compiled by GCC with `-fsplit-stack` and
  `-fstack-clash-protection`, and linked with lld, it can crash in a function
  with the attribute `no_split_stack`.

  In a function with a large frame, lld recognizes the stack check by its first
  instruction, which calculates an address below the stack pointer
  (`adjustPrologueForCrossSplitStack` in `lld/ELF/Arch/X86_64.cpp`). With
  `-fstack-clash-protection`, a function without a check can start with the same
  instruction, because GCC uses it for the end address of a loop that accesses
  each page of the frame. lld changed this address, and the function allocated
  more stack than it released.

  The tests used GCC 11.4, 12.3 and 16.2. In Ubuntu, GCC enables
  `-fcf-protection` by default, which hides the bug.

  <details>
  <summary>Test program</summary>

  ```c
  /* probe.c */
  #include <stdio.h>

  __attribute__((noinline, no_split_stack)) void f(void) {
    char buf[100000];
    __asm__ volatile("" : : "r"(buf) : "memory");
    puts("f");
  }

  int main(void) {
    f();
  }
  ```

  ```
  $ gcc -O2 -fsplit-stack -fstack-clash-protection -fcf-protection=none -fuse-ld=lld probe.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Main thread's stack does not grow, fixed by commit [3a0f50119410]

  If a program with `-fsplit-stack` is linked with lld and with the libgcc of
  GCC 11 or older, the stack of its main thread does not grow.

  A constructor in libgcc sets the stack limit of this thread. In these
  versions, it is in the section `.ctors.65535`. GNU ld moves it to the section
  `.init_array`, but lld does not, and the startup files of current systems only
  run the constructors in `.init_array`. The limit then stays zero, so that
  every check finds enough space.

  <details>
  <summary>Test program</summary>

  The program is `deep.c` from "No effect on other targets". The test ran on
  Ubuntu 22.04 with GCC 11.4.

  ```
  $ clang -fsplit-stack -fuse-ld=lld deep.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Crash with a shadow stack, fixed by commit [a76e4dbfaee0]

  If a program is compiled with `-fsplit-stack` and `-fcf-protection=return`,
  and linked with lld, it crashes if it uses a shadow stack. This second stack
  only contains the return addresses, and the CPU compares them with those on
  the normal stack.

  lld marks a program as compatible with shadow stacks if all its object files
  are marked. The code for `-fsplit-stack` in libgcc is marked, too, but
  released versions do not support shadow stacks. lld now checks this
  (`readSecurityNotes` in `lld/ELF/Driver.cpp`) and does not mark the program,
  so that it runs without a shadow stack. The libgcc of the fork of GCC supports
  shadow stacks ([2787b7cab93], [c84252d9844]).

  So far, the bug only affects a few programs, because glibc does not enable the
  shadow stack unless `GLIBC_TUNABLES` is set as below. It also needs a 64-bit
  program, a CPU with shadow stacks, Linux 6.6 or later, and glibc 2.39 or
  later. The tests ran in the emulator Bochs with Linux 7.3.9 and glibc 2.44.

  <details>
  <summary>Test program</summary>

  ```c
  /* shstk.c */
  #include <unistd.h>

  /* The C library is not compiled with -fsplit-stack. */
  __attribute__((noinline)) void f(void) {
    getpid();
  }

  int main(void) {
    getpid();
    f();
  }
  ```

  ```
  $ clang -fsplit-stack -fcf-protection=return -fuse-ld=lld shstk.c
  $ GLIBC_TUNABLES=glibc.cpu.hwcaps=SHSTK ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

[fibonacci.cc]: https://github.com/olk/gcc/blob/master/libstdc++-v3/testsuite/performance/experimental/fiber_context/fibonacci.cc
[3370c2f55f03]: https://github.com/llvm/llvm-project/commit/3370c2f55f037281e82052bcab74d13fb99fb368
[3992a2d62422]: https://github.com/olk/llvm-project/commit/3992a2d624228a91d6cd934a6f41109db95d60c0
[61182f5ca0d8]: https://github.com/olk/llvm-project/commit/61182f5ca0d83ab011841149933374e9be1fe873
[fb0f71f23b26]: https://github.com/olk/llvm-project/commit/fb0f71f23b26b540d00e38fbac5626d88583e813
[7cf84cc853bc]: https://github.com/olk/llvm-project/commit/7cf84cc853bc01d8151a4af74120df0f69fbb5d4
[3e2c787b8132]: https://github.com/olk/llvm-project/commit/3e2c787b81323da487a7ba01e68214e5cc50b507
[6564b0ebef6d]: https://github.com/olk/llvm-project/commit/6564b0ebef6d1e4d731a8a011b45703a0652318a
[546d79ce7693]: https://github.com/olk/llvm-project/commit/546d79ce7693b3f4a9cd00a349140841228c1150
[425457e19fa9]: https://github.com/olk/llvm-project/commit/425457e19fa901282bc2198099cd8af908e43c7a
[9fe22543636e]: https://github.com/olk/llvm-project/commit/9fe22543636e42f1c862b45dfc5548029c3bf458
[c6e3c5beebe2]: https://github.com/olk/llvm-project/commit/c6e3c5beebe2bd2136876207c91902e75253b451
[46278fb73761]: https://github.com/olk/llvm-project/commit/46278fb73761b65f6324928c3a333ac4f45e8a8a
[7fcf7a9a88f9]: https://github.com/olk/llvm-project/commit/7fcf7a9a88f9a50fdd9b9a1460b6cd4e57661494
[26cf96430b77]: https://github.com/olk/llvm-project/commit/26cf96430b774a8d905e3dca1cc2ea90d090d4a8
[98c0c736e58f]: https://github.com/olk/llvm-project/commit/98c0c736e58f92260e4fa185686950ca1c8ca371
[882bf6dd95a7]: https://github.com/olk/llvm-project/commit/882bf6dd95a7c916680e764824f12cb78d781af4
[9a8368221ec6]: https://github.com/olk/llvm-project/commit/9a8368221ec6c9b8b4001bf823abe5677ae86701
[bb41e6a88a47]: https://github.com/olk/llvm-project/commit/bb41e6a88a47e1a186e071c541939f3d33354089
[94c532d1da60]: https://github.com/olk/llvm-project/commit/94c532d1da602a34fa5c7921d07c985938ab8b0e
[898194e079e]: https://github.com/olk/gcc/commit/898194e079e29e304e1753cd484049c295cbe384
[d40720ad83b3]: https://github.com/olk/llvm-project/commit/d40720ad83b3db8b76111a7b600045b44cb2b791
[3a0f50119410]: https://github.com/olk/llvm-project/commit/3a0f50119410ecc5bccf05fd30402f2b9584b2d4
[a76e4dbfaee0]: https://github.com/olk/llvm-project/commit/a76e4dbfaee078d132e7f9f68ac841f79064d070
[2787b7cab93]: https://github.com/olk/gcc/commit/2787b7cab93852f3c67b2de0e5c3b18eb083a241
[c84252d9844]: https://github.com/olk/gcc/commit/c84252d984446cf46f4c484efa149780ef81d1bc
[issue 19571]: https://github.com/llvm/llvm-project/issues/19571
[issue 243318]: https://github.com/llvm/llvm-project/issues/243318
[issue 85616]: https://github.com/llvm/llvm-project/issues/85616

---

# The LLVM Compiler Infrastructure

[![OpenSSF Scorecard](https://api.securityscorecards.dev/projects/github.com/llvm/llvm-project/badge)](https://securityscorecards.dev/viewer/?uri=github.com/llvm/llvm-project)
[![OpenSSF Best Practices](https://www.bestpractices.dev/projects/8273/badge)](https://www.bestpractices.dev/projects/8273)
[![libc++](https://github.com/llvm/llvm-project/actions/workflows/libcxx-pr-conformance-tests.yaml/badge.svg?branch=main&event=schedule)](https://github.com/llvm/llvm-project/actions/workflows/libcxx-pr-conformance-tests.yaml?query=event%3Aschedule)

Welcome to the LLVM project!

This repository contains the source code for LLVM, a toolkit for the
construction of highly optimized compilers, optimizers, and run-time
environments.

The LLVM project has multiple components. The core of the project is
itself called "LLVM". This contains all of the tools, libraries, and header
files needed to process intermediate representations and convert them into
object files. Tools include an assembler, disassembler, bitcode analyzer, and
bitcode optimizer.

C-like languages use the [Clang](https://clang.llvm.org/) frontend. This
component compiles C, C++, Objective-C, and Objective-C++ code into LLVM bitcode
-- and from there into object files, using LLVM.

Other components include:
the [libc++ C++ standard library](https://libcxx.llvm.org),
the [LLD linker](https://lld.llvm.org), and more.

## Getting the Source Code and Building LLVM

Consult the
[Getting Started with LLVM](https://llvm.org/docs/GettingStarted.html#getting-the-source-code-and-building-llvm)
page for information on building and running LLVM.

For information on how to contribute to the LLVM project, please take a look at
the [Contributing to LLVM](https://llvm.org/docs/Contributing.html) guide.

## Getting in touch

Join the [LLVM Discourse forums](https://discourse.llvm.org/), [Discord
chat](https://discord.gg/xS7Z362),
[LLVM Office Hours](https://llvm.org/docs/GettingInvolved.html#office-hours) or
[Regular sync-ups](https://llvm.org/docs/GettingInvolved.html#online-sync-ups).

The LLVM project has adopted a [code of conduct](https://llvm.org/docs/CodeOfConduct.html) for
participants to all modes of communication within the project.
