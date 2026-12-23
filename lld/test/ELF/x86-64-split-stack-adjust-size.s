# REQUIRES: x86

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=x86_64 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=x86_64 b.s -o b.o

# RUN: ld.lld @args -o default
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex default | FileCheck %s -DSIZE=1049088
# RUN: ld.lld @args --split-stack-adjust-size=4096 -o small
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex small | FileCheck %s -DSIZE=4608
# RUN: ld.lld @args --split-stack-adjust-size=0 -o zero
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex zero | FileCheck %s -DSIZE=512

# CHECK-LABEL: <caller>:
# CHECK-NEXT:    leaq -[[SIZE]](%rsp), %r11
# CHECK-NEXT:    cmpq %fs:112, %r11
# CHECK-NEXT:    jbe
# CHECK-NEXT:    callq {{.*}} <non_split>
# CHECK-NEXT:    retq
# CHECK-NEXT:    callq {{.*}} <__morestack_non_split>

## The offset of the lea has 32 bits.
# RUN: ld.lld @args --split-stack-adjust-size=2147483136 -o max
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex max | FileCheck %s -DSIZE=2147483648
# RUN: not ld.lld @args --split-stack-adjust-size=2147483137 -o /dev/null 2>&1 | FileCheck %s --check-prefix=OVERFLOW
# OVERFLOW: error: a.o:(function caller: .text+0x0): split-stack prologue adjustment overflows

#--- args
a.o b.o --defsym __morestack=0x100 --defsym __morestack_non_split=0x200

#--- a.s
.globl _start
_start:
.type caller,@function
caller:
  leaq -512(%rsp), %r11
  cmpq %fs:0x70, %r11
  jbe 1f
  callq non_split
  retq
1:
  callq __morestack
  retq
.size caller, .-caller

.section .note.GNU-split-stack,"",@progbits

#--- b.s
.globl non_split
.type non_split,@function
non_split:
  retq
