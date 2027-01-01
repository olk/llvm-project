# REQUIRES: aarch64
## GCC generates no stack check in a function without a frame. If such a function
## ends with a call of code compiled without -fsplit-stack, this code has only
## the stack that the callers of the function leave. So they need more stack.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=aarch64 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=aarch64 b.s -o b.o
# RUN: llvm-mc -filetype=obj -triple=aarch64 runtime.s -o runtime.o
# RUN: llvm-readobj -r a.o | FileCheck %s --check-prefix=RELOC
# RUN: ld.lld -e 0 a.o b.o runtime.o -o out
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out | FileCheck %s
# RUN: cat a.s no-split.s > c.s && llvm-mc -filetype=obj -triple=aarch64 c.s -o a.o
# RUN: ld.lld -e 0 a.o b.o runtime.o -o out
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out | FileCheck %s

## The call of a local function in the same section has no relocation, and that
## of one in another section refers to the section.
# RELOC:      Section ({{.*}}) .rela.text {
# RELOC-NOT:    local
# RELOC:        R_AARCH64_CALL26 .text.other 0x4

# CHECK-LABEL: <global>:
# CHECK-NEXT:    b {{.*}} <non_split>
# CHECK-LABEL: <local>:
# CHECK-NEXT:    cbz x0
# CHECK-NEXT:    b {{.*}} <global>
# CHECK-LABEL: <local_to_local>:
# CHECK-NEXT:    b {{.*}} <local>
## With -fno-plt, calls take the address from the GOT.
# CHECK-LABEL: <global_got>:
# CHECK:         br x16

# CHECK-LABEL: <calls_global>:
# CHECK:         sub x10, sp, #257, lsl #12
# CHECK-LABEL: <calls_local>:
# CHECK:         sub x10, sp, #257, lsl #12
# CHECK-LABEL: <calls_local_to_local>:
# CHECK:         sub x10, sp, #257, lsl #12
# CHECK-LABEL: <calls_other_section>:
# CHECK:         sub x10, sp, #257, lsl #12
# CHECK-LABEL: <calls_other_file>:
# CHECK:         sub x10, sp, #257, lsl #12
# CHECK-LABEL: <calls_global_got>:
# CHECK:         sub x10, sp, #257, lsl #12
# CHECK-LABEL: <calls_through_got>:
# CHECK:         sub x10, sp, #257, lsl #12
# CHECK:         blr x0

## It is not enough to change the check once: this function also calls non_split.
# CHECK-LABEL: <calls_both>:
# CHECK:         sub x10, sp, #257, lsl #12

## These functions do not lead to ordinary code.
# CHECK-LABEL: <takes_address>:
# CHECK-LABEL: <tail_calls_split>:
# CHECK-NEXT:    b {{.*}} <calls_harmless>
# CHECK-LABEL: <loop>:
# CHECK-LABEL: <calls_harmless>:
# CHECK:         sub x10, sp, #32{{$}}

#--- a.s
.macro func name, binding=globl
.\binding \name
.type \name,@function
\name:
.endm

.macro check
  mrs x16, tpidr_el0
  sub x10, sp, #32
  ldr x16, [x16, #8]
  cmp x10, x16
  b.lo 2f
1:
.endm

.macro end name
  ret
2:
  adr x12, 3f
  b __morestack
3:
  b 1b
.size \name, .-\name
.endm

.macro caller name, callees:vararg
func \name
  check
.irp callee, \callees
  bl \callee
.endr
  end \name
.endm

func global
  b non_split
.size global, .-global

func local, local
  cbz x0, 1f
  b global
1:
  ret
.size local, .-local

func local_to_local, local
  b local
.size local_to_local, .-local_to_local

func global_got
  adrp x16, :got:non_split
  ldr x16, [x16, :got_lo12:non_split]
  br x16
.size global_got, .-global_got

caller calls_global, global
caller calls_local, local
caller calls_local_to_local, local_to_local
caller calls_other_section, other
caller calls_other_file, other_file
caller calls_global_got, global_got

func calls_through_got
  check
  adrp x0, :got:global
  ldr x0, [x0, :got_lo12:global]
  blr x0
  end calls_through_got

caller calls_both, non_split, global

func takes_address
  adrp x0, non_split
  add x0, x0, :lo12:non_split
  ret
.size takes_address, .-takes_address

func tail_calls_split
  b calls_harmless
.size tail_calls_split, .-tail_calls_split

func loop
  cbnz x0, loop
  b loop
.size loop, .-loop

caller calls_harmless, takes_address, tail_calls_split, loop

.section .text.other,"ax",@progbits
  nop
func other, local
  b local_to_local
.size other, .-other

.section .note.GNU-split-stack,"",@progbits

#--- b.s
.globl other_file
.type other_file,@function
other_file:
  b global
.size other_file, .-other_file
.section .note.GNU-split-stack,"",@progbits

#--- no-split.s
.section .note.GNU-no-split-stack,"",@progbits

#--- runtime.s
.globl non_split
.type non_split,@function
non_split:
  ret

.globl __morestack
.type __morestack,@function
__morestack:
  ret
