# REQUIRES: aarch64
## Functions compiled with -fsplit-stack that call code compiled without need
## more stack. lld changes the size in their stack checks, or lets them call
## __morestack_non_split.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=aarch64 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=aarch64 b.s -o b.o
# RUN: llvm-mc -filetype=obj -triple=aarch64 split.s -o split.o
# RUN: llvm-mc -filetype=obj -triple=aarch64 shared.s -o shared.o
# RUN: ld.lld -shared shared.o -soname=shared.so -o shared.so
# RUN: ld.lld -e 0 a.o b.o split.o shared.so -o out
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out | FileCheck %s --check-prefixes=CHECK,DEFAULT
# RUN: ld.lld -e 0 a.o b.o split.o shared.so -o out.1000 --split-stack-adjust-size=1000
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out.1000 | FileCheck %s --check-prefixes=CHECK,A1000
# RUN: ld.lld -e 0 a.o b.o split.o shared.so -o out.0 --split-stack-adjust-size=0
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out.0 | FileCheck %s --check-prefixes=CHECK,A0
# RUN: ld.lld -e 0 a.o b.o split.o shared.so -o out.max --split-stack-adjust-size=2147483647
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out.max | FileCheck %s --check-prefix=MAX

## The order of the instructions can be different.
# CHECK-LABEL:  <small>:
# CHECK-NEXT:     mrs x16, TPIDR_EL0
# DEFAULT-NEXT:   sub x10, sp, #257, lsl #12
# A1000-NEXT:     sub x10, sp, #1040{{$}}
# A0-NEXT:        sub x10, sp, #32{{$}}
# CHECK-NEXT:     ldr x16, [x16, #8]
# CHECK-NEXT:     cmp x10, x16
# CHECK-NEXT:     b.lo
# CHECK:          b {{.*}} <__morestack>
# CHECK-LABEL:  <scheduled>:
# CHECK-NEXT:     mov x9, sp
# DEFAULT-NEXT:   sub x10, sp, #257, lsl #12
# A1000-NEXT:     sub x10, sp, #2, lsl #12
# A0-NEXT:        sub x10, sp, #4080{{$}}
# CHECK-NEXT:     mrs x16, TPIDR_EL0
# CHECK-NEXT:     ldr x16, [x16, #8]
# CHECK-NEXT:     cmp x10, x16
# CHECK-NEXT:     b.lo
# CHECK:          b {{.*}} <__morestack>

## With code of -O0, __morestack follows the check.
# CHECK-LABEL:  <unoptimized>:
# DEFAULT:        sub x10, sp, #257, lsl #12
# CHECK:          b.hs
# CHECK:          b {{.*}} <__morestack>

## Frames that need several instructions. The second one has a scalable part.
# CHECK-LABEL:  <large>:
# DEFAULT-NEXT:   sub x10, sp, #260, lsl #12
# A1000-NEXT:     sub x10, sp, #5, lsl #12
# A0-NEXT:        sub x10, sp, #4, lsl #12
# CHECK-NEXT:     sub x10, x10, #1664
# CHECK:          b {{.*}} <__morestack>
# CHECK-LABEL:  <scalable>:
# DEFAULT-NEXT:   sub x10, sp, #257, lsl #12
# CHECK:          addvl x10, x10, #-2
# CHECK:          b {{.*}} <__morestack>

## Code in front of the check.
# CHECK-LABEL:  <instrumented>:
# CHECK-NEXT:     bti c
# CHECK-NEXT:     nop
# CHECK-NEXT:     b
# CHECK-COUNT-7:  nop
# CHECK-NEXT:     mrs x16, TPIDR_EL0
# DEFAULT-NEXT:   sub x10, sp, #257, lsl #12
# CHECK:          b {{.*}} <__morestack>

## The size does not fit into the instruction.
# CHECK-LABEL:  <overflow>:
# DEFAULT-NEXT:   sub x10, sp, #4095, lsl #12
# A1000-NEXT:     sub x10, sp, #4095, lsl #12
# A0-NEXT:        sub x10, sp, #4095, lsl #12
# CHECK-NEXT:     mrs x16, TPIDR_EL0
# CHECK-NEXT:     ldr x16, [x16, #8]
# DEFAULT-NEXT:   cmn xzr, xzr
# A1000-NEXT:     cmn xzr, xzr
# A0-NEXT:        cmp x10, x16
# CHECK-NEXT:     b.lo
# DEFAULT:        b {{.*}} <__morestack_non_split>
# A1000:          b {{.*}} <__morestack_non_split>
# A0:             b {{.*}} <__morestack>

## GCC compares the stack pointer itself if the frame is small. It uses x16 to
## subtract some sizes.
# CHECK-LABEL:  <gcc_small>:
# CHECK-NEXT:     mrs x16, TPIDR_EL0
# CHECK-NEXT:     ldr x16, [x16, #8]
# CHECK-NEXT:     cmn xzr, xzr
# CHECK-NEXT:     b.lo
# CHECK:          sub x10, sp, #128{{$}}
# CHECK:          b {{.*}} <__morestack_non_split>
# CHECK-LABEL:  <gcc_unoptimized>:
# CHECK:          cmn xzr, xzr
# CHECK-NEXT:     b.hs
# CHECK-NEXT:     sub x10, sp, #64{{$}}
# CHECK:          b {{.*}} <__morestack_non_split>
# CHECK-LABEL:  <gcc_scheduled>:
# CHECK-NEXT:     sub x10, sp, #64{{$}}
# CHECK:          cmn xzr, xzr
# CHECK:          b {{.*}} <__morestack_non_split>
## With -frename-registers, GCC uses other registers for the limit.
# CHECK-LABEL:  <gcc_renamed>:
# CHECK-NEXT:     mrs x3, TPIDR_EL0
# CHECK-NEXT:     ldr x5, [x3, #8]
# CHECK-NEXT:     cmn xzr, xzr
# CHECK:          b {{.*}} <__morestack_non_split>
# CHECK-LABEL:  <gcc_renamed_large>:
# CHECK-NEXT:     mrs x3, TPIDR_EL0
# CHECK-NEXT:     ldr x5, [x3, #8]
# DEFAULT-NEXT:   sub x10, sp, #257, lsl #12
# A1000-NEXT:     sub x10, sp, #2, lsl #12
# A0-NEXT:        sub x10, sp, #4064{{$}}
# CHECK-NEXT:     cmp x10, x5
# CHECK:          b {{.*}} <__morestack>
# CHECK-LABEL:  <gcc_large>:
# CHECK-NEXT:     mov w16, #20016
# CHECK-NEXT:     sub x10, sp, x16
# CHECK-NEXT:     mrs x16, TPIDR_EL0
# CHECK-NEXT:     ldr x16, [x16, #8]
# CHECK-NEXT:     cmn xzr, xzr
# CHECK-NEXT:     b.lo
# CHECK:          b {{.*}} <__morestack_non_split>

## The code of other functions is not known, too, if they are in a shared
## library, if a resolver chooses them, or if only their address is taken.
# CHECK-LABEL:  <calls_shared>:
# DEFAULT:        sub x10, sp, #257, lsl #12
# CHECK-LABEL:  <calls_ifunc>:
# DEFAULT:        sub x10, sp, #257, lsl #12
# CHECK-LABEL:  <takes_address>:
# DEFAULT:        sub x10, sp, #257, lsl #12

## Calls of split-stack functions need no change.
# CHECK-LABEL:  <calls_split>:
# CHECK-NEXT:     mrs x16, TPIDR_EL0
# CHECK-NEXT:     sub x10, sp, #32{{$}}
# CHECK:          b {{.*}} <__morestack>
# CHECK-LABEL:  <gcc_calls_split>:
# CHECK:          cmp sp, x16
# CHECK:          b {{.*}} <__morestack>

## Check for the additional stack before the switch to another one.
# CHECK-LABEL:  <__morestack_non_split>:
# DEFAULT-NEXT:   mov w16, #0
# DEFAULT-NEXT:   movk w16, #16, lsl #16
# A1000-NEXT:     mov w16, #1008
# A1000-NEXT:     movk w16, #0, lsl #16
# A0-NEXT:        mov w16, #0
# A0-NEXT:        movk w16, #0, lsl #16
# CHECK-NEXT:     sub x10, x10, x16
# CHECK-NEXT:     mrs x16, TPIDR_EL0
# CHECK-NEXT:     ldr x16, [x16, #8]
# CHECK-NEXT:     cmp x10, x16
# CHECK-NEXT:     b.lo 0x[[#%x,SLOW:]]
# CHECK-NEXT:     mov x16, x12
# CHECK-NEXT:     br x16
# CHECK-NEXT:     [[#SLOW]]: b {{.*}} <__morestack>

## A shared library can call undefined functions, which have no type.
# RUN: ld.lld -shared a.o split.o -o out.so
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out.so | FileCheck %s --check-prefix=UNDEFINED
# UNDEFINED-LABEL: <small>:
# UNDEFINED:         sub x10, sp, #257, lsl #12
# UNDEFINED:         bl {{.*}} <non_split@plt>
# UNDEFINED-LABEL: <takes_address>:
# UNDEFINED:         sub x10, sp, #257, lsl #12
# UNDEFINED:         ldr x0, [x0, #{{.*}}]

## Instructions are little-endian on big-endian targets, too.
# RUN: llvm-mc -filetype=obj -triple=aarch64_be a.s -o a.be.o
# RUN: llvm-mc -filetype=obj -triple=aarch64_be b.s -o b.be.o
# RUN: llvm-mc -filetype=obj -triple=aarch64_be split.s -o split.be.o
# RUN: llvm-mc -filetype=obj -triple=aarch64_be shared.s -o shared.be.o
# RUN: ld.lld -shared shared.be.o -soname=shared.so -o shared.be.so
# RUN: ld.lld -e 0 a.be.o b.be.o split.be.o shared.be.so -o out.be
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out.be | FileCheck %s --check-prefixes=CHECK,DEFAULT

# MAX-LABEL:    <small>:
# MAX:            sub x10, sp, #32{{$}}
# MAX:            cmn xzr, xzr
# MAX:            b {{.*}} <__morestack_non_split>
# MAX-LABEL:    <__morestack_non_split>:
# MAX-NEXT:       mov w16, #0
# MAX-NEXT:       movk w16, #32768, lsl #16

## Use __morestack_non_split of the runtime, if there is one. A linked function
## without a change does not get one.
# RUN: llvm-mc -filetype=obj -triple=aarch64 runtime.s -o runtime.o
# RUN: ld.lld -e 0 a.o b.o split.o shared.so runtime.o -o out.runtime
# RUN: llvm-nm out.runtime | FileCheck %s --check-prefix=RUNTIME --implicit-check-not=non_split
# RUNTIME: T __morestack_non_split
# RUNTIME: T non_split
# RUN: ld.lld -e 0 split.o b.o -o out.split
# RUN: llvm-nm out.split | FileCheck %s --check-prefix=SPLIT --implicit-check-not=non_split
# SPLIT: T non_split

#--- a.s
.macro func name
.globl \name
.type \name,@function
\name:
.endm

.macro limit
  mrs x16, tpidr_el0
  ldr x16, [x16, #8]
.endm

## The code of a function behind the comparison
.macro body name, callee=non_split
  b.lo 2f
1:
  bl \callee
  ret
2:
  adr x12, 3f
  b __morestack
3:
  b 1b
.size \name, .-\name
.endm

func small
  mrs x16, tpidr_el0
  sub x10, sp, #32
  ldr x16, [x16, #8]
  cmp x10, x16
  body small

func scheduled
  mov x9, sp
  sub x10, sp, #4080
  limit
  cmp x10, x16
  body scheduled

func unoptimized
  mrs x16, tpidr_el0
  sub x10, sp, #32
  ldr x16, [x16, #8]
  cmp x10, x16
  b.hs 1f
  adr x12, 1f
  b __morestack
1:
  bl non_split
  ret
.size unoptimized, .-unoptimized

func large
  sub x10, sp, #4, lsl #12
  sub x10, x10, #1664
  limit
  cmp x10, x16
  body large

.arch_extension sve
func scalable
  sub x10, sp, #16
  addvl x10, x10, #-2
  limit
  cmp x10, x16
  body scalable

func instrumented
  hint #34
  nop
  b .+32
.rept 7
  nop
.endr
  mrs x16, tpidr_el0
  sub x10, sp, #32
  ldr x16, [x16, #8]
  cmp x10, x16
  body instrumented

func overflow
  sub x10, sp, #4095, lsl #12
  limit
  cmp x10, x16
  body overflow

func gcc_small
  limit
  cmp sp, x16
  b.lo 2f
1:
  bl non_split
  ret
2:
  sub x10, sp, #128
  adr x12, 3f
  b __morestack
3:
  b 1b
.size gcc_small, .-gcc_small

func gcc_unoptimized
  limit
  cmp sp, x16
  b.hs 1f
  sub x10, sp, #64
  adr x12, 1f
  b __morestack
1:
  bl non_split
  ret
.size gcc_unoptimized, .-gcc_unoptimized

func gcc_scheduled
  sub x10, sp, #64
  limit
  cmp sp, x16
  body gcc_scheduled

func gcc_renamed
  mrs x3, tpidr_el0
  ldr x5, [x3, #8]
  cmp sp, x5
  body gcc_renamed

func gcc_renamed_large
  mrs x3, tpidr_el0
  ldr x5, [x3, #8]
  sub x10, sp, #4064
  cmp x10, x5
  body gcc_renamed_large

func gcc_large
  mov w16, #20016
  sub x10, sp, x16
  limit
  cmp x10, x16
  body gcc_large

func calls_shared
  sub x10, sp, #32
  limit
  cmp x10, x16
  body calls_shared, shared

func calls_ifunc
  sub x10, sp, #32
  limit
  cmp x10, x16
  body calls_ifunc, ifunc

func takes_address
  sub x10, sp, #32
  limit
  cmp x10, x16
  b.lo 2f
1:
  adrp x0, :got:non_split
  ldr x0, [x0, :got_lo12:non_split]
  br x0
2:
  adr x12, 3f
  b __morestack
3:
  b 1b
.size takes_address, .-takes_address

.section .note.GNU-split-stack,"",@progbits

#--- split.s
.globl calls_split
.type calls_split,@function
calls_split:
  mrs x16, tpidr_el0
  sub x10, sp, #32
  ldr x16, [x16, #8]
  cmp x10, x16
  b.hs 1f
  adr x12, 1f
  b __morestack
1:
  bl gcc_calls_split
  ret
.size calls_split, .-calls_split

.globl gcc_calls_split
.type gcc_calls_split,@function
gcc_calls_split:
  mrs x16, tpidr_el0
  ldr x16, [x16, #8]
  cmp sp, x16
  b.hs 1f
  sub x10, sp, #32
  adr x12, 1f
  b __morestack
1:
  bl calls_split
  ret
.size gcc_calls_split, .-gcc_calls_split

.section .note.GNU-split-stack,"",@progbits

#--- b.s
.globl non_split
.type non_split,@function
non_split:
  ret

.globl ifunc
.type ifunc,@gnu_indirect_function
ifunc:
  ret

.globl __morestack
.hidden __morestack
.type __morestack,@function
__morestack:
  ret

#--- shared.s
.globl shared
.type shared,@function
shared:
  ret

#--- runtime.s
.globl __morestack_non_split
.type __morestack_non_split,@function
__morestack_non_split:
  ret
