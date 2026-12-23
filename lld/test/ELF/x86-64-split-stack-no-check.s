# REQUIRES: x86
## A function without a stack check can begin with the leaq of a check. GCC uses
## it to probe the stack in a loop with -fstack-clash-protection. lld must not
## change it.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=x86_64 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=x86_64 b.s -o b.o
# RUN: ld.lld a.o b.o --defsym __morestack=0x100 --defsym __morestack_non_split=0x200 -o out
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out | FileCheck %s

# CHECK-LABEL: <probe_r10>:
# CHECK-NEXT:    leaq -65536(%rsp), %r10
# CHECK-NEXT:    subq $4096, %rsp

# CHECK-LABEL: <probe_r11>:
# CHECK-NEXT:    leaq -65536(%rsp), %r11
# CHECK-NEXT:    subq $4096, %rsp

#--- a.s
.macro probe reg
.type probe_\reg,@function
probe_\reg:
  leaq -65536(%rsp), %\reg
1:
  subq $4096, %rsp
  orq $0, (%rsp)
  cmpq %\reg, %rsp
  jne 1b
  callq non_split
  addq $65536, %rsp
  retq
.size probe_\reg, .-probe_\reg
.endm

.globl _start
_start:
probe r10
probe r11

.section .note.GNU-split-stack,"",@progbits
.section .note.GNU-no-split-stack,"",@progbits

#--- b.s
.globl non_split
.type non_split,@function
non_split:
  retq
