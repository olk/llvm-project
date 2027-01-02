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

The table in [Supported platforms](#supported-platforms) shows where it is
available.

## Stacks of fibers

- By default, the library allocates a stack for each fiber: 256 KiB on 64-bit
  PowerPC, 128 KiB on other 64-bit targets, 64 KiB on 32-bit targets. The option
  `-ffiber-stack-size=` sets another size. The stack only takes memory that the
  fiber uses, and an inaccessible page below it ends the program if the stack
  overflows.

- The program can provide the stack as a `std::span<std::byte>`, with a function
  that releases it after the fiber has ended. The smallest accepted stack is
  8 KiB on i386, 12 KiB on x86-64 and MIPS o32, 24 KiB on 64-bit PowerPC, and
  16 KiB on AArch64, RISC-V 64-bit, LoongArch 64-bit, s390x, MIPS n64 and 64-bit
  SPARC.

- With `-fsplit-stack`, the stacks grow when they are too small, also those from
  the program. The table [below](#supported-platforms) shows the platforms that
  support this.

- If a program runs with a hardware shadow stack, each fiber has one of its own.
  This is available on GNU/Linux for x86-64 (`-fcf-protection=return`) and
  AArch64 (`-mbranch-protection=gcs`), and was tested in emulators only. LLVM's
  libunwind has to be built with `LIBUNWIND_ENABLE_CET=ON` or
  `LIBUNWIND_ENABLE_GCS=ON` for this.

- As an extension, `std::experimental::unwind()` ends a suspended fiber early
  and destroys the objects on its stack.

For details, see the
[design document of libc++](libcxx/docs/DesignDocs/FiberContext.md) and
"Segmented Stacks" in the
[Clang User's Manual](clang/docs/UsersManual.md#segmented-stacks).

## Supported platforms

The table shows which platforms support fibers, and where their stacks can grow
with `-fsplit-stack`:

| System          | Processor                     | Target                  | `fiber_context` | `-fsplit-stack` | Tested         |
|:----------------|:------------------------------|:------------------------|:---------------:|:---------------:|:---------------|
| GNU/Linux       | x86-64                        | x86_64-linux-gnu        |       yes       |       yes       | yes            |
| GNU/Linux       | x86-64, x32 ABI               | x86_64-linux-gnux32     |       no        |       no        |                |
| GNU/Linux       | i386                          | i686-linux-gnu          |       yes       |       yes       | yes            |
| GNU/Linux       | AArch64                       | aarch64-linux-gnu       |       yes       |       yes       | in QEMU        |
| GNU/Linux       | 32-bit Arm                    | arm-linux-gnueabihf     |       no        |       no        |                |
| GNU/Linux       | 64-bit LoongArch              | loongarch64-linux-gnu   |       yes       |       no        | in QEMU        |
| GNU/Linux       | MIPS, o32 ABI                 | mipsel-linux-gnu        |       yes       |       no        | in QEMU        |
| GNU/Linux       | MIPS, n64 ABI                 | mips64el-linux-gnuabi64 |       yes       |       no        | in QEMU        |
| GNU/Linux       | 32-bit PowerPC                | powerpc-linux-gnu       |       no        |       no        |                |
| GNU/Linux       | 64-bit PowerPC, big endian    | powerpc64-linux-gnu     |       yes       |       no        | in QEMU        |
| GNU/Linux       | 64-bit PowerPC, little endian | powerpc64le-linux-gnu   |       yes       |       no        | in QEMU        |
| GNU/Linux       | 32-bit RISC-V                 | riscv32-linux-gnu       |       no        |       no        |                |
| GNU/Linux       | 64-bit RISC-V                 | riscv64-linux-gnu       |       yes       |       no        | in QEMU        |
| GNU/Linux       | s390x                         | s390x-linux-gnu         |       yes       |       no        | in QEMU        |
| GNU/Linux       | 64-bit SPARC                  | sparc64-linux-gnu       |       yes       |       no        | in QEMU        |
| Linux with musl | x86-64                        | x86_64-linux-musl       |       yes       |       no        | yes            |
| Linux with musl | i386                          | i686-linux-musl         |       yes       |       no        | yes            |
| Android         | x86-64                        | x86_64-linux-android    |       yes       |       no        | in a container |
| Android         | i386                          | i686-linux-android      |       yes       |       no        | in a container |
| FreeBSD         | x86-64                        | x86_64-unknown-freebsd  |       yes       |       no        | yes            |
| FreeBSD         | i386                          | i386-unknown-freebsd    |       yes       |       no        | yes            |
| OpenBSD         | x86-64                        | x86_64-unknown-openbsd  |       yes       |       no        | yes            |
| OpenBSD         | i386                          | i386-unknown-openbsd    |       yes       |       no        | yes            |
| NetBSD          | x86-64                        | x86_64-unknown-netbsd   |       yes       |       no        | yes            |
| NetBSD          | i386                          | i386-unknown-netbsd     |       yes       |       no        | yes            |
| macOS           | x86-64                        | x86_64-apple-macosx     |       yes       |       no        | in Darling     |
| macOS           | arm64                         | arm64-apple-macosx      |       yes       |       no        | in QEMU        |
| AIX             | PowerPC                       | powerpc-ibm-aix7.2      |       no        |       no        |                |
| Windows         | all                           | x86_64-w64-mingw32      |       no        |       no        |                |

GNU/Linux means Linux with glibc. Tested means that the tests of libc++ and
libc++abi for fibers pass. On the three platforms with `-fsplit-stack`, those in
`cross-project-tests/split-stack` pass, too. For other processors than x86, the
tests ran in the emulator QEMU. One of them, `library_stack.pass.cpp`, fails
there, because QEMU ignores the memory limit that it sets. MIPS was tested with
little and big endian. FreeBSD 14.5, OpenBSD 8.0 and NetBSD 11.1 ran in virtual
machines. The tests for Android ran in a container with its C library, not on a
device. Those for macOS did not run on a Mac, but on Linux: for x86-64 in
[Darling](https://www.darlinghq.org), for arm64 in QEMU.

`-fsplit-stack` needs glibc, because the limit of the stack is in a field of
glibc's data for each thread. Clang only supports the option for x86-64, i386
and AArch64, and reports an error for all other targets. In released versions of
Clang, it only works on x86. On AArch64, programs need libgcc from the
[fork of GCC](https://github.com/olk/gcc), because that of GCC has no runtime
for the option there. Big-endian AArch64 was not tested.

Clang also accepts fibers for most other combinations of a processor with "yes"
and a system with ELF files, such as AArch64 with musl or FreeBSD, and x86-64
with illumos, but this is not tested. Fibers are not available in MIPS16 and
microMIPS code, with the ABI n32 on MIPS, on 32-bit LoongArch and 32-bit SPARC,
and in arm64e programs for macOS. A program can check the macro
`__cpp_lib_experimental_fiber_context`, which the header only defines if the
target supports fibers.

The fork of GCC supports more processors, also with `-fsplit-stack`.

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
LoongArch, s390x, PowerPC, MIPS and SPARC ports were tested in QEMU; no
benchmark figures from emulation are given.

## Bugs of LLVM that this fork fixes

Unless an entry says something else, these bugs are in released versions of LLVM
and in its main branch.

### Split stacks

These bugs concern the option `-fsplit-stack`. The first 16 are in the compiler,
the other eight in the linker lld.

Unless an entry says something else, all tested versions have the bug: Clang and
lld 13 to 23 and trunk (commit [3a4efaefc258]). The tests used the packages of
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

- Missing protection of `alloca`, fixed by commit [d42ce9637f66]

  With `-fsplit-stack`, the option `-fstack-clash-protection` does not protect
  `alloca` and variable-length arrays in a thread whose stack does not grow. A
  large one can go beyond the guard page below the stack, so that the function
  writes to other memory.

  The function checks the limit of the stack before it allocates the memory.
  Therefore, the compiler left out the accesses to each page that otherwise end
  the program at the guard page (`EmitLoweredSegAlloca` in
  `llvm/lib/Target/X86/X86ISelLowering.cpp`). But a new thread only has such a
  limit if it was started with `pthread_create` by code that was linked with
  `-fsplit-stack`. Otherwise, the limit is 0, and the check always succeeds.

  <details>
  <summary>Test program</summary>

  ```c
  /* guard.c */
  #include <alloca.h>
  #include <stdio.h>
  #include <threads.h>

  static char other[1000];

  /* The memory is so large that its first bytes are in the array other. */
  static int run(void *arg) {
    char *sp = __builtin_frame_address(0);
    char *p = alloca(sp - other - 500);
    __asm__ volatile("movb $1, %0" : "=m"(*p));
    return 0;
  }

  int main(void) {
    thrd_t thread;
    thrd_create(&thread, run, 0);
    thrd_join(thread, 0);
    for (int i = 0; i < 1000; ++i)
      if (other[i] != 0)
        printf("other has changed\n");
  }
  ```

  ```
  $ clang -O2 -fsplit-stack -fstack-clash-protection guard.c
  $ ./a.out
  other has changed
  ```

  The program should end with a segmentation fault.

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

  Clang now reports an error for all targets except x86-64, i386 and AArch64
  Linux with glibc. Other C libraries do not reserve memory for the stack limit,
  and libgcc has no `__morestack` for ARM.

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
  $ clang --target=riscv64-linux-gnu -fsplit-stack deep.c
  $ qemu-riscv64 -L /usr/riscv64-linux-gnu a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Crash of static programs with ifunc resolvers, fixed by commit
  [754c7d91451a]

  With `-fsplit-stack` and `-static`, a program can crash before it calls
  `main`. This happens if it contains an ifunc resolver, which is a function
  that chooses the code of another function when the program starts. The
  attribute `ifunc` names such a resolver.

  The limit of the stack is in glibc's data for each thread, and the thread
  pointer contains the address of this data. But in a static program, glibc 2.43
  and older versions call the resolvers before they set the thread pointer, so
  the check reads from an invalid address. Clang now generates no check for a
  resolver (`checkAliases` in `clang/lib/CodeGen/CodeGenModule.cpp`). If it
  calls other functions of the program, these still need the attribute
  `no_split_stack`.

  <details>
  <summary>Test program</summary>

  ```c
  /* ifunc.c */
  static int generic(void) {
    return 1;
  }

  static int avx2(void) {
    return 1;
  }

  /* The C library calls this function at the start of the program. */
  int (*resolve(void))(void) {
    __builtin_cpu_init();
    return __builtin_cpu_supports("avx2") ? avx2 : generic;
  }

  int f(void) __attribute__((ifunc("resolve")));

  int main(void) {
    return f() != 1;
  }
  ```

  ```
  $ clang -fsplit-stack -static ifunc.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Wrong values with `-enable-ipra`, fixed by commit [8173201415a4]

  With `-fsplit-stack` and `-mllvm -enable-ipra`, a function call can change
  variables of the caller.

  This option of the back end is for interprocedural register allocation. The
  caller keeps values in registers that the called function does not use. If
  this function runs on a new stack segment, `__morestack` changes some of them
  (`adjustForSegmentedStacks` in `llvm/lib/Target/X86/X86FrameLowering.cpp`).

  <details>
  <summary>Test program</summary>

  ```c
  /* registers.c */
  #include <stdio.h>

  static volatile int depth;

  static __attribute__((noinline)) int next(int n) {
    char buf[1000];
    __asm__ volatile("" : : "r"(buf) : "memory");
    return n + 1;
  }

  /* Call next from different places on the stack. */
  static __attribute__((noinline)) int errors(void) {
    char buf[10];
    __asm__ volatile("" : : "r"(buf) : "memory");
    int n = depth;
    int count = next(n) != n + 1;
    depth = depth + 1;
    if (depth < 1000)
      count += errors();
    __asm__ volatile("" : : "r"(buf) : "memory");
    return count;
  }

  int main(void) {
    puts(errors() ? "wrong" : "right");
  }
  ```

  ```
  $ clang -O2 -fsplit-stack -mllvm -enable-ipra registers.c
  $ ./a.out
  wrong
  ```

  </details>

- Wrong arguments in the debugger, fixed by commit [b12c425cc37c]

  With `-fsplit-stack`, a debugger can show wrong arguments when it stops at the
  start of a function.

  The debug information contains the end of the prologue, where the debugger
  sets such a breakpoint. This was in front of the stack check, and the function
  had no frame with the arguments there (`findPrologueEndLoc` in
  `llvm/lib/CodeGen/AsmPrinter/DwarfDebug.cpp`).

  <details>
  <summary>Test program</summary>

  ```c
  /* debug.c */
  __attribute__((noinline)) int f(int n) {
    return n + 1;
  }

  int main(void) {
    return f(41) != 42;
  }
  ```

  ```
  $ clang -g -fsplit-stack debug.c
  $ gdb -batch -ex "break f" -ex run a.out | grep "Breakpoint 1,"
  Breakpoint 1, f (n=0) at debug.c:2
  ```

  The debugger should show `n=41`.

  </details>

- Wrong caller on i386, fixed by commit [604bc4d4c0a2]

  On i386, a debugger or a profiler finds a wrong caller if it stops a function
  right before the call of `__morestack`. If a signal handler unwinds the stack
  there, the program can crash.

  The function pushes the sizes of its arguments and of its frame for
  `__morestack`. The unwind information did not describe this
  (`adjustForSegmentedStacks` in `llvm/lib/Target/X86/X86FrameLowering.cpp`), so
  the frame size was taken for the return address.

  <details>
  <summary>Test program</summary>

  ```c
  /* caller.c */
  __attribute__((noinline)) void f(void) {
    char buf[100000];
    __asm__ volatile("" : : "r"(buf) : "memory");
  }

  int main(void) {
    f();
  }
  ```

  ```
  $ clang -m32 -g -O2 -fsplit-stack caller.c
  $ gdb -batch -ex "break *f" -ex run -ex "stepi 5" -ex bt a.out | grep "#1"
  #1  0x000186a0 in ?? ()
  ```

  The debugger should show `main`. The wrong address is the frame size, 100000.

  </details>

- Error for debug information in assembly code, fixed by commit [6affd84a9e54]

  With `-g` and `-fsplit-stack`, assemblers reject the assembly code that Clang
  writes. This happens with `-fno-integrated-as`, or if you assemble the output
  of `-S`.

  Clang 13 to 21 do not have the bug.

  A function starts with the stack check, which belongs to no line of the source
  code. Behind it, Clang set the line to 0 and the file to 1 (`beginInstruction`
  in `llvm/lib/CodeGen/AsmPrinter/DwarfDebug.cpp`). But in DWARF 5, the first
  file has the number 0, and a file 1 often does not exist.

  <details>
  <summary>Test program</summary>

  ```c
  /* lines.c */
  void f(void) {
  }

  int main(void) {
    f();
  }
  ```

  ```
  $ clang -g -fsplit-stack -fno-integrated-as lines.c
  /tmp/lines-2a4953.s: Assembler messages:
  /tmp/lines-2a4953.s:21: Error: unassigned file number 1
  ...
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

- Too little stack for functions of the program, fixed by commit [1245180b5312]

  If a shared library is compiled with `-fsplit-stack` and linked with lld, the
  program can crash when the library calls a function of the program that was
  compiled without this option.

  lld has to change the stack check of the caller, as in the previous entry. But
  when it links the library, the function of the program is undefined, and its
  symbol has no type. lld only looked for calls of symbols with the type of a
  function (`adjustSplitStackFunctionPrologues` in `lld/ELF/InputSection.cpp`).

  <details>
  <summary>Test program</summary>

  ```c
  /* plugin.c */
  #ifdef PLUGIN

  /* The program contains this function. */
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

  #else

  /* The stack of this function cannot grow. */
  void f(void) {
    char buf[30000];
    __asm__ volatile("movb $0, %0" : "=m"(buf[0]));
  }

  void g(int n);

  int main(void) {
    g(2000);
  }

  #endif
  ```

  ```
  $ clang -fsplit-stack -fPIC -shared -fuse-ld=lld -DPLUGIN plugin.c -o plugin.so
  $ clang plugin.c ./plugin.so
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

### Stack clash protection

These bugs concern the option `-fstack-clash-protection` on x86-64 and i386.
With this option, a function that allocates memory on the stack accesses each
page of it. If the stack is full, the program then ends at the guard page below
the stack and cannot write to other memory.

Unless an entry says something else, all tested versions have the bug: Clang 13
to 23 and trunk (commit [3a4efaefc258]). The tests used the packages of Ubuntu
22.04 and apt.llvm.org, with GCC 11.4 and glibc 2.35.

- Missing protection, fixed by commits [919716cd5974], [0a8abad4553f] and
  [d065cb728d57]

  In three cases, a function can write to memory behind the guard page although
  it was compiled with `-fstack-clash-protection`:

  - It passes a large structure by value, and its frame has no memory for
    arguments. This is so if it uses `alloca` or a variable-length array
    ([pull request 254169]), or if it stores the arguments of other calls with
    `push` instructions. It then allocated the memory for the structure right
    before the call, without an access to each page
    (`eliminateCallFramePseudoInstr` in
    `llvm/lib/Target/X86/X86FrameLowering.cpp`).
  - It uses `alloca` or a variable-length array. The loop that accesses each
    page did not access the end of the memory (`EmitLoweredProbedAlloca` in
    `llvm/lib/Target/X86/X86ISelLowering.cpp`), and the function aligned the
    stack pointer only after this loop (`LowerDYNAMIC_STACKALLOC`). So memory
    with a large alignment ([pull request 257892]), and even the return address
    of the next call, could be behind the guard page.
  - It has more than a page of variables, but calls no other function. On
    x86-64, up to 128 bytes of them were in the red zone below the stack
    pointer, so that the first access could be too far away from the one before
    (`emitPrologue` in `X86FrameLowering.cpp`).

  The test program runs each case on a stack that is nearly full, and then looks
  for changes in the memory behind the guard page.

  <details>
  <summary>Test program</summary>

  ```c
  /* gaps.c */
  #include <alloca.h>
  #include <pthread.h>
  #include <stdio.h>
  #include <sys/mman.h>
  #include <sys/wait.h>
  #include <unistd.h>

  enum { page = 4096, size = 16 * page };

  /* Below the stack of the thread are a guard page and other memory. */
  static char *other, *stack;

  struct large {
    char data[3 * page];
  } value = {"x"};

  /* The compiler cannot know this length. */
  int length = 2000;

  #define USE(p) __asm__ volatile("" : : "r"(p) : "memory")
  /* Use the stack except for its last n bytes. */
  #define LEAVE(n) USE(alloca((char *)alloca(length) - stack - (n)))

  __attribute__((noinline)) static void callee(struct large s) {
    USE(&s);
  }

  static void *arguments(void *p) {
    LEAVE(1000);
    callee(value);
    return p;
  }

  static void *alignment(void *p) {
    LEAVE(1000);
    char *buf = __builtin_alloca_with_align(length, 4 * page * 8);
    buf[0] = 1;
    USE(buf);
    return p;
  }

  __attribute__((noinline)) static void leaf(void) {
    char buf[page + 100];
    buf[0] = 1;
    USE(buf);
  }

  static void *leaf_function(void *p) {
    LEAVE(64);
    leaf();
    return p;
  }

  int main(void) {
    void *(*test[])(void *) = {arguments, alignment, leaf_function};
    const char *name[] = {"arguments", "alignment", "leaf function"};
    for (int i = 0; i < 3; ++i) {
      char *p = mmap(0, 4 * size, PROT_READ | PROT_WRITE,
                     MAP_SHARED | MAP_ANONYMOUS, -1, 0);
      other = p + (size - (unsigned long)p % size);
      stack = other + size;
      mprotect(stack - page, page, PROT_NONE);
      if (fork() == 0) {
        pthread_t thread;
        pthread_attr_t attr;
        pthread_attr_init(&attr);
        pthread_attr_setstack(&attr, stack, 2 * size);
        pthread_create(&thread, &attr, test[i], 0);
        pthread_join(thread, 0);
        _exit(0);
      }
      wait(0);
      for (int j = 0; j < size - page; ++j)
        if (other[j] != 0) {
          printf("%s: other memory has changed\n", name[i]);
          break;
        }
    }
  }
  ```

  ```
  $ clang -O2 -fstack-clash-protection gaps.c
  $ ./a.out
  arguments: other memory has changed
  alignment: other memory has changed
  leaf function: other memory has changed
  ```

  The program should print nothing.

  </details>

- Lost changes of variables, fixed by commit [383473dbb5f3]

  If a function uses `alloca` or a variable-length array, changes that another
  thread makes to its other variables can get lost, even if they are atomic
  ([pull request 257888]).

  The loop that accesses each page of the new memory started at the old top of
  the stack. It wrote the value back that it had read there
  (`EmitLoweredProbedAlloca` in `llvm/lib/Target/X86/X86ISelLowering.cpp`). If
  this was a variable, and another thread changed it in the meantime, it got its
  old value again.

  <details>
  <summary>Test program</summary>

  ```c
  /* lost.c */
  #include <pthread.h>
  #include <stdatomic.h>
  #include <stdio.h>

  static atomic_int finished;

  static void *add(void *counter) {
    for (int i = 0; i < 10000000; ++i)
      atomic_fetch_add((atomic_int *)counter, 1);
    finished = 1;
    return 0;
  }

  __attribute__((noinline)) void run(int n) {
    atomic_int counter[n];
    counter[0] = 0;
    pthread_t thread;
    pthread_create(&thread, 0, add, counter);
    while (!finished) {
      char buf[n];
      __asm__ volatile("" : : "r"(buf) : "memory");
    }
    pthread_join(thread, 0);
    printf("%d\n", counter[0]);
  }

  int main(void) {
    run(1);
  }
  ```

  ```
  $ clang -O2 -fstack-clash-protection lost.c
  $ ./a.out
  267120
  ```

  The program should print 10000000. The wrong number differs from run to run.

  </details>

- Overwritten registers, fixed by commit [269d39f98394]

  A function with a large frame, or with a variable that needs an alignment of
  4096 bytes or more, can overwrite a register that still has a value.

  It allocates its frame in a loop, and the compiler always took the same
  register for the end of this loop: `r11`, or `eax` on i386
  (`emitStackProbeInlineGenericLoop` and `BuildStackAlignAND` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`). But this register can have an
  argument, for example with the attributes `regparm` and `preserve_none`
  ([issue 239045]), or a value from code in front of the allocation
  ([issue 237885]). Functions with the attributes `interrupt`
  ([issue 247028]) and `no_caller_saved_registers` have to preserve it for their
  callers.

  On Windows, calls of `__chkstk` with `-mcmodel=large` overwrote `r11` as well.
  See [Calling conventions on x86](#calling-conventions-on-x86).

  <details>
  <summary>Test program</summary>

  ```c
  /* eax.c */
  #include <stdio.h>

  __attribute__((regparm(1), noinline)) void f(int a) {
    char buf[100000];
    __asm__ volatile("" : : "r"(buf) : "memory");
    printf("%d\n", a);
  }

  int main(void) {
    f(1);
  }
  ```

  ```
  $ clang -m32 -O2 -fstack-clash-protection eax.c
  $ ./a.out
  -8024872
  ```

  The program should print 1.

  </details>

- Crash of functions that can return early, fixed by commit [269d39f98394]

  A function can crash if it can return early, and has a variable that needs an
  alignment of 4096 bytes or more ([pull request 257885]).

  With optimization, such a function only allocates its frame if it does not
  return early. The compiler put the loop that aligns the stack in front of this
  code (`BuildStackAlignAND` in `llvm/lib/Target/X86/X86FrameLowering.cpp`), but
  the jump to it still went behind the loop. So the function did not save its
  frame pointer, and returned with a wrong stack pointer.

  <details>
  <summary>Test program</summary>

  ```c
  /* early.c */
  #include <stdio.h>

  __attribute__((noinline)) int f(int a) {
    if (a == 0)
      return 0;
    _Alignas(4096) char buf[100];
    __asm__ volatile("" : : "r"(buf) : "memory");
    return a;
  }

  int main(void) {
    printf("%d\n", f(1));
  }
  ```

  ```
  $ clang -O2 -fstack-clash-protection early.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  The program should print 1.

  </details>

- Crash after inline assembly that changes the frame pointer, fixed by commit
  [49ca4ff08295]

  If inline assembly changes `rbp`, or `ebp` on i386, the function can return
  with a wrong value in this register, and its caller crashes.

  The function saves its frame pointer in front of such code and keeps the stack
  aligned. The compiler used the same internal instruction for this as for the
  allocation of a frame with `-fstack-clash-protection`, but did not replace it
  by machine code (`emitSPUpdate` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`). So the stack pointer did not
  change, and the function took the frame pointer from the wrong address.

  Clang 13 to 19 do not have the bug.

  <details>
  <summary>Test program</summary>

  ```c
  /* rbp.c */
  void f(void) {
    __asm__ volatile("" : : : "rbp");
  }

  int main(void) {
    f();
  }
  ```

  ```
  $ clang -fstack-clash-protection rbp.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

### Calling conventions on x86

These bugs concern functions on x86-64 and i386 with an attribute that changes
the calling convention, for example `preserve_most`, `regcall` or `ms_abi`. Such
a function has to preserve other registers than an ordinary function, or gets
its arguments in other registers. The last two bugs also concern ordinary
functions.

All tested versions have the bugs: Clang 13 to 23 and trunk (commit
[3a4efaefc258]). The tests used the packages of Ubuntu 22.04 and apt.llvm.org,
with the package `gcc-mingw-w64-x86-64` for Windows. Clang 13 to 17 only find
its libraries with the option `-L`. The programs for Windows ran in Wine 10, not
on Windows, unless an entry says something else.

- Overwritten `rax`, fixed by commit [914e8fb190ba]

  A function can return with the size of its frame in `rax`, or `eax` on i386,
  although it has to preserve this register for its caller
  ([pull request 241621]). This happens if the frame has 4 KiB or more on
  Windows, or more than 2 GiB on other systems.

  On Windows, a function with such a frame passes its size in `rax` to another
  function, which accesses each page of the frame: `__chkstk`, or
  `___chkstk_ms` with MinGW.

  The bug concerns functions with the attributes `preserve_most`,
  `preserve_all`, `no_caller_saved_registers` and `interrupt`, unless they use
  the register elsewhere and therefore save it. The compiler only checked
  whether the register contains an argument (`isEAXLiveIn` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`).

  <details>
  <summary>Test program</summary>

  ```c
  /* rax.c */
  #include <stdio.h>

  __attribute__((preserve_most, noinline)) void f(void) {
    char buf[SIZE];
    __asm__ volatile("" : : "r"(buf) : "memory");
  }

  int main(void) {
    int rax;
    __asm__ volatile("" : "=a"(rax) : "0"(1));
    f();
    __asm__ volatile("" : "+a"(rax));
    printf("%d\n", rax);
  }
  ```

  ```
  $ clang --target=x86_64-w64-mingw32 -O2 -DSIZE=5000 rax.c
  $ wine a.exe
  5000
  $ clang -O2 -DSIZE=3000000000 rax.c
  $ ./a.out
  -1294967400
  ```

  The program should print 1 in both cases.

  </details>

- Wrong caller while a function saves vector registers, fixed by commit
  [1a30f49bb62d]

  If a program stops while a function saves vector registers, a debugger or a
  profiler finds a wrong caller, and an unwinder can crash. Programs for Windows
  use another kind of unwind information and do not have this bug.

  Functions with attributes such as `ms_abi`, `regcall` and `preserve_all` have
  to preserve vector registers for their callers. They allocate their stack
  frame and then save these registers there. But if a function had no frame
  pointer, its unwind information only described the frame after the last of
  these instructions (`emitPrologue` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`). Before that, unwinders took other
  data of the stack for the return address.

  <details>
  <summary>Test program</summary>

  ```c
  /* saves.c */
  __attribute__((noinline)) void g(void) {
    __asm__ volatile("");
  }

  /* The function g may change xmm6 to xmm15, so f has to save them. */
  __attribute__((ms_abi, noinline)) void f(void) {
    g();
  }

  int main(void) {
    f();
  }
  ```

  ```
  $ clang -g -O2 saves.c
  $ gdb -batch -ex "break *f" -ex run -ex "stepi 4" -ex bt a.out | grep "#1"
  #1  0x0000001000000001 in ?? ()
  ```

  The debugger should show `main`. The wrong address varies.

  </details>

- Overwritten variables with `-mno-stack-arg-probe`, fixed by commit
  [2256b6b23274]

  On Windows and UEFI, variables of a function can change when an exception or
  an interrupt occurs ([pull request 241621]).

  This concerns functions with the attributes `preserve_most`, `preserve_all`,
  `preserve_none`, `regcall`, `sysv_abi` and `interrupt` that call no other
  function and are compiled with `-mno-stack-arg-probe`. They had a red zone,
  which means that up to 128 bytes of their variables were below the stack
  pointer. Linux does not overwrite this memory, but Windows and UEFI can do it.
  The compiler only checked the calling convention, not the system
  (`has128ByteRedZone` in `llvm/lib/Target/X86/X86FrameLowering.cpp`). Clang 20,
  the first version for UEFI, has the bug there even without the option.

  If such a function saves a vector register, the compiler can also stop with the
  error "offset is not a multiple of 16".

  <details>
  <summary>Test program</summary>

  ```c
  /* redzone.c */
  #include <stdio.h>
  #include <windows.h>

  /* Continue after the breakpoint. */
  LONG CALLBACK handler(EXCEPTION_POINTERS *e) {
    ++e->ContextRecord->Rip;
    return EXCEPTION_CONTINUE_EXECUTION;
  }

  __attribute__((preserve_most, noinline)) void f(int *sum) {
    volatile int a[20];
    for (int i = 0; i < 20; ++i)
      a[i] = 1;
    __debugbreak();
    *sum = 0;
    for (int i = 0; i < 20; ++i)
      *sum += a[i];
  }

  int main(void) {
    int sum;
    AddVectoredExceptionHandler(1, handler);
    __asm__ volatile("vpcmpeqd %ymm15, %ymm15, %ymm15");
    f(&sum);
    printf("%d\n", sum);
  }
  ```

  ```
  $ clang --target=x86_64-w64-mingw32 -O2 -mno-stack-arg-probe redzone.c
  $ wine a.exe
  10
  ```

  The program should print 20. It needs a CPU with AVX, because Wine only
  overwrites this memory if the program uses AVX registers. Similar programs also
  showed the bug on Windows Server 2022 and on UEFI firmware in QEMU.

  </details>

- Overwritten `r11` with `-mcmodel=large`, fixed by commit [dccfe253c0d5]

  On Windows, a function with a frame of 4 KiB or more can overwrite `r11`
  although this register still has a value, if it was compiled with
  `-mcmodel=large` ([issue 239045]).

  With this option, the function calls `__chkstk` through a register, and the
  compiler always took `r11` (`emitStackProbeCall` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`). But this register can contain an
  argument of functions with the attributes `regcall` and `preserve_none`. And
  functions with `regcall`, `no_caller_saved_registers` and `interrupt` have to
  preserve it for their callers.

  <details>
  <summary>Test program</summary>

  ```c
  /* r11.c */
  #include <stdio.h>

  __attribute__((regcall, noinline)) void f(int a, int b, int c, int d, int e,
                                            int f, int g, int h, int i) {
    char buf[5000];
    __asm__ volatile("" : : "r"(buf) : "memory");
    printf("%d\n", i);
  }

  int main(void) {
    f(1, 2, 3, 4, 5, 6, 7, 8, 9);
  }
  ```

  ```
  $ clang --target=x86_64-w64-mingw32 -O2 -mcmodel=large r11.c
  $ wine a.exe
  1073751776
  ```

  The program should print 9.

  </details>

- Wrong argument with a frame of more than 2 GiB, fixed by commit
  [1b92292ee0b3]

  On Windows, a function with more than 2 GiB of variables can lose its first
  argument, or crash, if this argument is in `rax`, as with the attribute
  `regcall` ([pull request 241621]).

  The function saves `rax` before it calls `__chkstk`, and restores it
  afterwards. The offset of the saved value did not fit into the 32 bits of the
  instruction and became negative (`emitPrologue` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`).

  <details>
  <summary>Test program</summary>

  ```c
  /* huge.c */
  #include <stdio.h>

  __attribute__((regcall, noinline)) void f(int a) {
    char buf[3000000000];
    __asm__ volatile("" : : "r"(buf) : "memory");
    printf("%d\n", a);
  }

  int main(void) {
    f(1);
  }
  ```

  ```
  $ clang --target=x86_64-w64-mingw32 -O2 -Wl,--stack,0x100000000 huge.c
  $ wine a.exe
  589505315
  ```

  The program should print 1.

  </details>

- Wrong values after an exception, fixed by commit [221a6e5311ed]

  A variable can have a wrong value after an exception that ends a function with
  an attribute such as `ms_abi`, `regcall` or `preserve_all` ([issue 112943]).

  Such a function preserves more registers than an ordinary one, so its callers
  can keep variables in them. But an exception skips the code that restores
  these registers, and unwinders only restore the registers that every function
  has to preserve. The compiler did not consider this
  (`getCustomEHPadPreservedMask` in `llvm/lib/Target/X86/X86RegisterInfo.cpp`).

  <details>
  <summary>Test program</summary>

  ```cpp
  /* catch.cpp */
  #include <cstdio>

  /* The function has to preserve xmm6, but an exception ends it. */
  __attribute__((ms_abi, noinline)) void f() {
    __asm__ volatile("pxor %%xmm6, %%xmm6" : : : "xmm6");
    throw 1;
  }

  __attribute__((noinline)) double g(double x) {
    try {
      f();
    } catch (int) {
    }
    return x + 1;
  }

  int main(int argc, char **) {
    printf("%g\n", g(argc));
  }
  ```

  ```
  $ clang++ -O2 catch.cpp
  $ ./a.out
  1
  ```

  The program should print 2.

  </details>

- End of the program with LLVM's libunwind, fixed by commit [def90c48bc4d]

  An exception can also end the program at such a function, if the program uses
  LLVM's libunwind instead of the unwinder of libgcc.

  The unwind information of the function says where it saves vector registers.
  On Linux, the library does not restore these registers, and it stopped with an
  error when it found such an entry (`libunwind/src/DwarfParser.hpp` and
  `libunwind/src/DwarfInstructions.hpp`). Now it ignores the entry, as libgcc
  does.

  <details>
  <summary>Test program</summary>

  This is the program `catch.cpp` of the previous entry, with another option.

  ```
  $ clang++ -O2 catch.cpp -lunwind
  $ ./a.out
  terminate called after throwing an instance of 'int'
  Aborted (core dumped)
  ```

  The program should print 2. It prints 1 if only the library has been fixed,
  and not the compiler.

  </details>

- Wrong argument with `regcall` on i386, fixed by commit [fbc2789704bb]

  If a function with the attribute `regcall` has five or more integer arguments,
  the fifth one can have a wrong value ([issue 247409]). This happens if the
  function has a variable-length array or calls `alloca`, and if it has to
  realign the stack. It does that for variables that are aligned to more than 16
  bytes, with the option `-mstackrealign`, and on Windows also for variables of
  type `double`.

  Such a function needs a base pointer, which is `esi` on i386. But the fifth
  argument is in `esi`, too, and the function overwrote it (`emitPrologue` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`). Now it does not need a base
  pointer (`llvm/lib/Target/X86/X86ArgumentStackSlotRebase.cpp`).

  Clang 20 and later can also stop with the error "Interference usage of base
  pointer/frame pointer". Functions that call a function with `regcall` can have
  both problems, too, if they need a base pointer.

  <details>
  <summary>Test program</summary>

  ```c
  /* regcall.c */
  #include <stdio.h>

  __attribute__((regcall, noinline)) int f(int a, int b, int c, int d, int e) {
    _Alignas(64) char buf[64];
    char array[a];
    __asm__ volatile("" : : "r"(buf), "r"(array) : "memory");
    return e + 1;
  }

  int main(void) { printf("%d\n", f(1, 2, 3, 4, 5)); }
  ```

  ```
  $ clang -m32 -O2 regcall.c
  $ ./a.out
  -3112959
  ```

  The program should print 6. The wrong number varies. Clang 20 to 23 and trunk
  stop with the error.

  </details>

- Wrong values with inline assembly that changes `rbx`, fixed by commit
  [b70fdf3eea8c]

  A function can use wrong arguments, return a wrong result, overwrite registers
  of its caller, or crash ([issue 258092], [issue 258093] and [issue 258096]).
  This happens if it fulfills three conditions:

  - It has a variable-length array or calls `alloca`.
  - It aligns a variable to more than 16 bytes.
  - It contains inline assembly that changes `rbx`, or `esi` on i386.

  Such a function needs another register for the address of its arguments. The
  compiler did not check whether this register already had a value
  (`emitPrologue` and `emitEpilogue` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`). If the inline assembly accessed
  an argument and a variable in memory, the compiler also used a wrong address.
  Now the function keeps the address of its arguments in its stack frame.

  With Clang 17 and later, debuggers also show wrong values for arguments on the
  stack of such a function. This is fixed by commit [d2cad1f2adbf]. On 32-bit
  Windows, commit [fbc2789704bb] fixes the bug with `esi`.

  <details>
  <summary>Test program</summary>

  ```c
  /* address.c */
  #include <stdio.h>

  typedef struct {
    long a[3];
  } S;

  __attribute__((noinline)) long f(int n, S s) {
    _Alignas(64) char buf[64];
    char array[n];
    long x;
    __asm__ volatile("" : : "r"(buf), "r"(array) : "memory");
    __asm__ volatile("mov %1, %%rbx\n\t"
                     "mov %%rbx, %0"
                     : "=m"(x) : "m"(s.a[1]) : "rbx");
    return x;
  }

  int main(void) {
    S s = {{1, 2, 3}};
    printf("%ld\n", f(10, s));
  }
  ```

  ```
  $ clang -O2 address.c
  $ ./a.out
  140726793224944
  ```

  The program should print 2. The wrong number varies. With Clang 13 to 16, the
  program crashes. Trunk stops with the error "invalid operand in inline asm".

  </details>

- Crash by an exception with inline assembly that changes `rbx`, fixed by
  commits [21fb13a87e19] and [cbb4860439f5]

  An exception can crash the program if it occurs in a function that fulfills
  the conditions of the previous entry. Clang 13 to 16 do not have the bug.

  The unwind information of such a function was not valid for the code behind
  the return (`llvm/lib/CodeGen/CFIInstrInserter.cpp`). The compiler usually
  puts a `throw` there. If the function had to preserve vector registers, as
  with the attribute `regcall`, a part of its unwind information had a wrong
  length (`emitCalleeSavedFrameMoves` in
  `llvm/lib/Target/X86/X86FrameLowering.cpp`).

  <details>
  <summary>Test program</summary>

  ```cpp
  /* cold.cpp */
  #include <cstdio>

  __attribute__((noinline)) int f(int n) {
    alignas(64) char buf[64];
    char *array = (char *)__builtin_alloca(n);
    __asm__ volatile("" : : "r"(buf), "r"(array) : "memory");
    __asm__ volatile("xor %%ebx, %%ebx" : : : "rbx");
    if (n > 100)
      throw n;
    return 0;
  }

  int main() {
    try {
      f(101);
    } catch (int n) {
      printf("%d\n", n);
    }
  }
  ```

  ```
  $ clang++ -O2 cold.cpp
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  The program should print 101.

  </details>

### Exceptions and unwinding

These bugs concern programs that throw exceptions or walk the stack on
processors other than x86. The first one is in the compiler. The others are in
LLVM's libunwind, which replaces the unwinder of libgcc if a program is linked
with `-lunwind`.

Unless an entry says something else, all tested versions have the bug: Clang and
libunwind 13 to 23 and trunk (commits [3a4efaefc258] and [a24e978b3904]). The
commands are those for a computer with the processor of the entry, but the tests
ran in QEMU, with GCC 14.2 and glibc 2.40 (MIPS) or 2.41. For the bugs in
libunwind, Clang 23.1.7 compiled the programs and all versions of the library.

- Wrong floating-point values on 64-bit MIPS, fixed by commit [6ed5180ed88b]

  On MIPS with the n64 ABI, floating-point variables can have wrong values after
  an exception.

  If a function saves a register, its unwind information says where, so that the
  unwinder can restore the register. For a floating-point register, Clang wrote
  a second entry, which replaced the one of the next register (`emitPrologue` in
  `llvm/lib/Target/Mips/MipsSEFrameLowering.cpp`). This is only right for the
  o32 ABI, which describes a 64-bit register as two registers.

  <details>
  <summary>Test program</summary>

  ```cpp
  /* float.cpp */
  #include <stdio.h>

  volatile int error = 1;

  __attribute__((noinline)) void f() {
    if (error)
      throw 1;
  }

  /* a, b and c stay in registers while f runs. */
  __attribute__((noinline)) double g(double a, double b, double c) {
    f();
    return a + b + c;
  }

  /* w, x, y and z also need such registers. */
  __attribute__((noinline)) double h(double w, double x, double y, double z) {
    try {
      g(4, 5, 6);
    } catch (int) {
    }
    return 1000 * w + 100 * x + 10 * y + z;
  }

  int main() {
    printf("%g\n", h(1, 2, 3, 4));
  }
  ```

  ```
  $ clang++ -O2 float.cpp
  $ ./a.out
  1034
  ```

  The program should print 1234. The output is from a little-endian system. A
  big-endian system prints 3143.

  </details>

- Wrong floating-point values on MIPS, fixed by commits [0982819b3460] and
  [c7f5b2839faa]

  With LLVM's libunwind, floating-point variables can have wrong values after an
  exception on MIPS.

  The library starts with the registers of the running function, but it did not
  copy the floating-point registers (`Registers_mips_o32` and
  `Registers_mips_newabi` in `libunwind/src/Registers.hpp`). After an exception,
  a register that no function had saved had an undefined value.

  With the o32 ABI on big-endian systems, the saved registers were wrong, too.
  The unwind information describes them in parts of 4 bytes, but the library
  read 8 bytes (`stepWithDwarf` in `libunwind/src/DwarfInstructions.hpp`).

  With the o32 ABI, versions 13 to 17 do not support floating-point registers
  unless they are built with `-mfp32` or `-mfp64`. The test program then ends
  with the message "terminate called".

  <details>
  <summary>Test program</summary>

  The program is `float.cpp` from "Wrong floating-point values on 64-bit MIPS".
  It should print 1234. The output is from a little-endian system with the o32
  ABI.

  ```
  $ clang++ -O2 float.cpp -lunwind
  $ ./a.out
  1204
  ```

  </details>

- Wrong floating-point values on PowerPC, fixed by commit [c7be9d6b5584]

  With LLVM's libunwind, floating-point variables can have wrong values after an
  exception on 64-bit little-endian PowerPC ([pull request 232532]).

  A floating-point register is one half of a vector register there. The library
  used the other half (`ppc64_vsr_t` in `libunwind/src/Registers.hpp`), so that
  it did not restore the registers. Versions 13 to 15 do not have the bug.

  <details>
  <summary>Test program</summary>

  The program is `float.cpp` from "Wrong floating-point values on 64-bit MIPS".
  It should print 1234.

  ```
  $ clang++ -O2 float.cpp -lunwind
  $ ./a.out
  4256
  ```

  </details>

- Wrong comparisons on PowerPC, fixed by commit [b3438835c9f6]

  With LLVM's libunwind, a program can take the wrong branch of an `if` after an
  exception on 64-bit big-endian PowerPC ([pull request 238317]).

  The compiler can keep the result of a comparison in the condition register. A
  function that changes this register saves it in 4 bytes of the stack. The
  library read 8 bytes and used the last 4 of them, which only contain old data
  (`stepWithDwarf` in `libunwind/src/DwarfInstructions.hpp`). It also restored
  only one of the three parts of the register that a function has to preserve.

  <details>
  <summary>Test program</summary>

  ```cpp
  /* compare.cpp */
  #include <stdio.h>
  #include <string.h>

  /* The result of the comparison stays in a register while f runs. */
  __attribute__((noinline)) void loop(int a, int b, int n, void (*f)()) {
    bool less = a < b;
    for (int i = 0; i < n; ++i) {
      f();
      if (less)
        printf("%d < %d\n", a, b);
    }
  }

  void error() {
    throw 1;
  }

  void f() {
    try {
      loop(1, 2, 1, error);
    } catch (int) {
    }
  }

  /* Set all bits of the memory that the stack uses next. */
  __attribute__((noinline)) void fill() {
    char buf[10000];
    memset(buf, 255, sizeof(buf));
    __asm__ volatile("" : : "r"(buf) : "memory");
  }

  int main() {
    fill();
    loop(2, 1, 1, f);
  }
  ```

  ```
  $ clang++ -O2 compare.cpp -lunwind
  $ ./a.out
  2 < 1
  ```

  The program should print nothing.

  </details>

- Wrong frame address on s390x, fixed by commit [f97bc86012aa]

  On s390x, the function `_Unwind_GetCFA` of LLVM's libunwind returns a wrong
  address.

  The result has to be the canonical frame address (CFA). On s390x, it is 160
  bytes above the stack pointer, because each function leaves this space for the
  function that it calls. The library returned the stack pointer
  (`_Unwind_GetCFA` in `libunwind/src/UnwindLevel1-gcc-ext.c`). Versions 13 and
  14 do not support s390x.

  <details>
  <summary>Test program</summary>

  ```cpp
  /* cfa.cpp */
  #include <stdio.h>
  #include <unwind.h>

  _Unwind_Reason_Code f(struct _Unwind_Context *context, void *sp) {
    printf("%lu\n", _Unwind_GetCFA(context) - (unsigned long)sp);
    return _URC_END_OF_STACK;
  }

  int main() {
    void *sp;
    __asm__("lgr %0, %%r15" : "=d"(sp));
    _Unwind_Backtrace(f, sp);
  }
  ```

  ```
  $ clang++ cfa.cpp -lunwind
  $ ./a.out
  0
  ```

  The program should print 160.

  </details>

- Crash with a guarded control stack, fixed by commit [ce3f4a828ceb]

  If an AArch64 program uses LLVM's libunwind and runs with a guarded control
  stack (GCS), it crashes when it throws an exception. This second stack only
  contains the return addresses, and the CPU compares them with those on the
  normal stack.

  The library continues the program at the code that handles the exception. To
  use a return instruction for this, it pushed the address of the code to the
  second stack with the instruction GCSPUSHM
  (`__libunwind_Registers_arm64_jumpto` in
  `libunwind/src/UnwindRegistersRestore.S`). Linux only permits this if the
  program has asked for it, and glibc does not do that. Now the library uses a
  jump.

  If a program is compiled with `-mbranch-protection=standard` or `bti`, the
  target of the jump has to be a BTI instruction. Clang inserts it since version
  21.1.1. If an older version compiled the code, the program still crashes.

  So far, the bug only affects a few programs, because glibc does not enable GCS
  unless `GLIBC_TUNABLES` is set as below. It also needs a CPU with GCS, Linux
  6.13 or later, glibc 2.41 or later, and a libunwind that is built with the
  option `LIBUNWIND_ENABLE_GCS=ON`, which exists since version 19.

  <details>
  <summary>Test program</summary>

  ```cpp
  /* throw.cpp */
  #include <stdio.h>

  int main() {
    try {
      throw 1;
    } catch (int) {
      puts("caught");
    }
  }
  ```

  ```
  $ clang++ -mbranch-protection=standard throw.cpp -lunwind
  $ GLIBC_TUNABLES=glibc.cpu.aarch64_gcs=3 ./a.out
  Illegal instruction (core dumped)
  ```

  </details>

- Wrong contents of ZA, fixed by commit [d2c7a0be854e]

  After an exception, an AArch64 program can continue with wrong contents of ZA,
  the matrix register of the Scalable Matrix Extension (SME). This happens if it
  uses LLVM's libunwind, built with `LIBUNWIND_ENABLE_GCS=ON`. The program does
  not have to run with a guarded control stack.

  If a function that uses ZA calls another one, the contents are only saved if
  the other function uses ZA, too. Before a function handles an exception, the
  unwinder has to complete this saving and switch ZA off. With the option above,
  the library enters the handler in another way (`__unw_phase2_resume` in
  `libunwind/src/UnwindLevel1.c`), and did not switch ZA off.

  Versions 22 and 23 and trunk have the bug. Versions 13 to 21 never switch ZA
  off, so that the program prints 2 with them even without the option.

  <details>
  <summary>Test program</summary>

  ```cpp
  /* za.cpp */
  #include <arm_sme.h>
  #include <stdio.h>
  #include <string.h>

  void f() {
    throw 1;
  }

  /* ZA of this function contains twos. */
  __arm_new("za") void g(void (*f)()) {
    char row[256];
    memset(row, 2, sizeof(row));
    svldr_za(0, row);
    f();
    svstr_za(0, row);
  }

  /* ZA of this function contains ones. */
  __arm_new("za") int h() {
    char row[256];
    memset(row, 1, sizeof(row));
    svldr_za(0, row);
    try {
      g(f);
    } catch (int) {
    }
    svstr_za(0, row);
    return row[0];
  }

  int main() {
    printf("%d\n", h());
  }
  ```

  ```
  $ clang++ -O2 -march=armv9-a+sme za.cpp -lunwind
  $ ./a.out
  2
  ```

  The program should print 1.

  </details>

### Floating-point arithmetic

The tests used Clang 13 to 23 and trunk (commit [3a4efaefc258]) from
apt.llvm.org. The commands are those for a computer with the processor of the
entry, but the program ran in QEMU, with GCC 14.2 and glibc 2.41.

- Wrong rounding on SPARC, fixed by commit [fd9b2125bf02]

  On 32-bit and 64-bit SPARC, a program that is compiled with `-frounding-math`
  can use wrongly rounded results after it has changed the rounding mode.

  A function can change the rounding mode, as `fesetround` does. The same
  computation can then have another result after the call. The part of the
  compiler for SPARC did not say so (`SparcTargetLowering` in
  `llvm/lib/Target/Sparc/SparcISelLowering.cpp`), so that the compiler used the
  first result again or moved the computation out of a loop. This does not
  happen with the pragma `STDC FENV_ACCESS ON` or the option
  `-ffp-model=strict`, because the compiler then also preserves floating-point
  exceptions.

  Only trunk has the bug, because Clang does not support the option on SPARC
  before commit [0deceaf48266] ([issue 225927]). Clang 13 to 23 print a warning
  and ignore the option, so that the test program prints 0 with them, too.

  <details>
  <summary>Test program</summary>

  ```c
  /* round.c */
  #include <fenv.h>
  #include <stdio.h>

  /* Compute a lower and an upper bound of a / b, and compare them. */
  __attribute__((noinline)) int differ(double a, double b) {
    fesetround(FE_DOWNWARD);
    double low = a / b;
    fesetround(FE_UPWARD);
    double high = a / b;
    return low < high;
  }

  int main() {
    printf("%d\n", differ(1, 3));
  }
  ```

  ```
  $ clang -O2 -frounding-math round.c -lm
  $ ./a.out
  0
  ```

  The program should print 1.

  </details>

[fibonacci.cc]: https://github.com/olk/gcc/blob/master/libstdc++-v3/testsuite/performance/experimental/fiber_context/fibonacci.cc
[3992a2d62422]: https://github.com/olk/llvm-project/commit/3992a2d624228a91d6cd934a6f41109db95d60c0
[61182f5ca0d8]: https://github.com/olk/llvm-project/commit/61182f5ca0d83ab011841149933374e9be1fe873
[fb0f71f23b26]: https://github.com/olk/llvm-project/commit/fb0f71f23b26b540d00e38fbac5626d88583e813
[7cf84cc853bc]: https://github.com/olk/llvm-project/commit/7cf84cc853bc01d8151a4af74120df0f69fbb5d4
[3e2c787b8132]: https://github.com/olk/llvm-project/commit/3e2c787b81323da487a7ba01e68214e5cc50b507
[6564b0ebef6d]: https://github.com/olk/llvm-project/commit/6564b0ebef6d1e4d731a8a011b45703a0652318a
[d42ce9637f66]: https://github.com/olk/llvm-project/commit/d42ce9637f66c9698567a0433244c267e697e796
[546d79ce7693]: https://github.com/olk/llvm-project/commit/546d79ce7693b3f4a9cd00a349140841228c1150
[425457e19fa9]: https://github.com/olk/llvm-project/commit/425457e19fa901282bc2198099cd8af908e43c7a
[9fe22543636e]: https://github.com/olk/llvm-project/commit/9fe22543636e42f1c862b45dfc5548029c3bf458
[c6e3c5beebe2]: https://github.com/olk/llvm-project/commit/c6e3c5beebe2bd2136876207c91902e75253b451
[46278fb73761]: https://github.com/olk/llvm-project/commit/46278fb73761b65f6324928c3a333ac4f45e8a8a
[754c7d91451a]: https://github.com/olk/llvm-project/commit/754c7d91451ac84e12ffd23536e8368fa0c9bc6e
[8173201415a4]: https://github.com/olk/llvm-project/commit/8173201415a42874fe453ec2d24bd24b614f851f
[b12c425cc37c]: https://github.com/olk/llvm-project/commit/b12c425cc37c25c95113325cd9d229ad4201cb96
[604bc4d4c0a2]: https://github.com/olk/llvm-project/commit/604bc4d4c0a27a2375eef1035d8df9293cb730bd
[6affd84a9e54]: https://github.com/olk/llvm-project/commit/6affd84a9e5402d2940ed80d78c7c03b94ad42b3
[7fcf7a9a88f9]: https://github.com/olk/llvm-project/commit/7fcf7a9a88f9a50fdd9b9a1460b6cd4e57661494
[26cf96430b77]: https://github.com/olk/llvm-project/commit/26cf96430b774a8d905e3dca1cc2ea90d090d4a8
[1245180b5312]: https://github.com/olk/llvm-project/commit/1245180b53128106aefe6656444441c971f48bec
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
[919716cd5974]: https://github.com/olk/llvm-project/commit/919716cd5974c36f791c0a05b0c55e811f084517
[0a8abad4553f]: https://github.com/olk/llvm-project/commit/0a8abad4553f575c4df03443ae77b700bcb83125
[d065cb728d57]: https://github.com/olk/llvm-project/commit/d065cb728d57cc7e1de41fc72acfd61b70687516
[383473dbb5f3]: https://github.com/olk/llvm-project/commit/383473dbb5f3023ab1413de1e5839fd3c286c613
[269d39f98394]: https://github.com/olk/llvm-project/commit/269d39f98394c9849e81b8ebb7693e1fa6bbe9c6
[49ca4ff08295]: https://github.com/olk/llvm-project/commit/49ca4ff08295101d3eecd27a4f1bab1705fa9f49
[914e8fb190ba]: https://github.com/olk/llvm-project/commit/914e8fb190baee384a220259aadc4baf72935eb9
[dccfe253c0d5]: https://github.com/olk/llvm-project/commit/dccfe253c0d50153f720a1a6ed71f45db7261682
[1b92292ee0b3]: https://github.com/olk/llvm-project/commit/1b92292ee0b30309257a02c30852b48cb624a79c
[1a30f49bb62d]: https://github.com/olk/llvm-project/commit/1a30f49bb62d5329d8360161ecbd6009e5a3f6d7
[2256b6b23274]: https://github.com/olk/llvm-project/commit/2256b6b2327438449ea9a3bee5d8cfe37a28c813
[221a6e5311ed]: https://github.com/olk/llvm-project/commit/221a6e5311edd88d3a1f9d722aa7f5584d531614
[def90c48bc4d]: https://github.com/olk/llvm-project/commit/def90c48bc4d31c71cb2ad57af57a9ae61263fcc
[b70fdf3eea8c]: https://github.com/olk/llvm-project/commit/b70fdf3eea8c9d27739f75598630ce844a92201d
[d2cad1f2adbf]: https://github.com/olk/llvm-project/commit/d2cad1f2adbf06605025fd777155d7e80d312d99
[fbc2789704bb]: https://github.com/olk/llvm-project/commit/fbc2789704bbb3345b7856034f11997e1bacd056
[5000315682f1]: https://github.com/olk/llvm-project/commit/5000315682f1c408614306ed01c06e7707d0f002
[21fb13a87e19]: https://github.com/olk/llvm-project/commit/21fb13a87e194f5cd2df79ed2cbd587758036dae
[cbb4860439f5]: https://github.com/olk/llvm-project/commit/cbb4860439f587b5b9f000363f645f07df124f86
[3a4efaefc258]: https://github.com/llvm/llvm-project/commit/3a4efaefc258bc34e5b5915f71206e081297e733
[a24e978b3904]: https://github.com/llvm/llvm-project/commit/a24e978b3904278cdbe16dfcc6da23f1658a04f4
[6ed5180ed88b]: https://github.com/olk/llvm-project/commit/6ed5180ed88befb1df59978f44e6aac71785b128
[0982819b3460]: https://github.com/olk/llvm-project/commit/0982819b346096f9c7abe66681a22ad6806108a1
[c7f5b2839faa]: https://github.com/olk/llvm-project/commit/c7f5b2839faa5615480b95064aff916bb923336b
[c7be9d6b5584]: https://github.com/olk/llvm-project/commit/c7be9d6b558448d3bbd335be30f6ae2325d58ff4
[b3438835c9f6]: https://github.com/olk/llvm-project/commit/b3438835c9f68e91ce5df8051aaece46e3da6284
[f97bc86012aa]: https://github.com/olk/llvm-project/commit/f97bc86012aa4848aced4b84d8ffd330cd037d38
[ce3f4a828ceb]: https://github.com/olk/llvm-project/commit/ce3f4a828cebe038f18bc55bf8946bf4d35617ec
[d2c7a0be854e]: https://github.com/olk/llvm-project/commit/d2c7a0be854e19bc142f85d110a73c049dccc25e
[fd9b2125bf02]: https://github.com/olk/llvm-project/commit/fd9b2125bf0228eaec3eeddde48ca14836d2a44a
[0deceaf48266]: https://github.com/llvm/llvm-project/commit/0deceaf482660723ad6dc2789b3f17eefab19ff4
[issue 19571]: https://github.com/llvm/llvm-project/issues/19571
[pull request 232532]: https://github.com/llvm/llvm-project/pull/232532
[pull request 238317]: https://github.com/llvm/llvm-project/pull/238317
[issue 243318]: https://github.com/llvm/llvm-project/issues/243318
[issue 85616]: https://github.com/llvm/llvm-project/issues/85616
[issue 225927]: https://github.com/llvm/llvm-project/issues/225927
[pull request 254169]: https://github.com/llvm/llvm-project/pull/254169
[pull request 257892]: https://github.com/llvm/llvm-project/pull/257892
[pull request 257888]: https://github.com/llvm/llvm-project/pull/257888
[pull request 257885]: https://github.com/llvm/llvm-project/pull/257885
[pull request 241621]: https://github.com/llvm/llvm-project/pull/241621
[issue 239045]: https://github.com/llvm/llvm-project/issues/239045
[issue 237885]: https://github.com/llvm/llvm-project/issues/237885
[issue 247028]: https://github.com/llvm/llvm-project/issues/247028
[issue 112943]: https://github.com/llvm/llvm-project/issues/112943
[issue 258092]: https://github.com/llvm/llvm-project/issues/258092
[issue 258093]: https://github.com/llvm/llvm-project/issues/258093
[issue 258096]: https://github.com/llvm/llvm-project/issues/258096
[issue 247409]: https://github.com/llvm/llvm-project/issues/247409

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

### Debug information

The tests used Clang 13 to 23 and trunk (commit [3a4efaefc258]) from
apt.llvm.org, and gdb 12.1.

- Missing members of structs and C++ classes, fixed by commit [5000315682f1]

  On x86-64, debuggers can show only the first eight bytes of a struct or C++
  class, and 0 for the rest. This happens in optimized code if the object is
  passed or returned by reference, for example a `std::string`, and if the
  compiler keeps its address on the stack and not in a register. Clang 17 and
  later have this bug.

  The compiler described the object as a value of eight bytes at this address,
  and not as the memory there (`MLocTracker::emitLoc` in
  `llvm/lib/CodeGen/LiveDebugValues/InstrRefBasedImpl.cpp`).

  <details>
  <summary>Test program</summary>

  ```cpp
  /* class.cpp */
  struct S {
    long a, b, c;
    S(long x) : a(x), b(x + 1), c(x + 2) {}
    S(const S &s) : a(s.a), b(s.b), c(s.c) {}
  };

  __attribute__((noinline)) void use() { __asm__ volatile("" : : : "memory"); }

  __attribute__((noinline)) long f(S s) {
    __asm__ volatile("" : : : "rbx", "r12", "r13", "r14", "r15");
    use();
    return s.c;
  }

  int main() { return f(S(1)) - 3; }
  ```

  ```
  $ clang++ -O1 -g -fno-omit-frame-pointer class.cpp
  $ gdb -q -batch -ex 'break use' -ex run -ex up -ex 'print s' a.out | tail -1
  $1 = {a = 1, b = 0, c = 0}
  ```

  The debugger should show `{a = 1, b = 2, c = 3}`.

  </details>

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
