# REQUIRES: x86
## With -Os, GCC loads the address of the variadic arguments in front of the
## split-stack check.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=x86_64 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=x86_64 b.s -o b.o
# RUN: ld.lld a.o b.o --defsym __morestack=0x100 --defsym __morestack_non_split=0x200 -o out
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out | FileCheck %s

# CHECK-LABEL: <variadic>:
# CHECK-NEXT:    leaq 8(%rsp), %r11
# CHECK-NEXT:    stc
# CHECK-NEXT:    nopl (%rax,%rax)
# CHECK-NEXT:    jae
# CHECK-NEXT:    callq {{.*}} <__morestack_non_split>
# CHECK-NEXT:    retq
# CHECK-NEXT:    leaq 24(%rbp), %r11

#--- a.s
.globl _start
_start:
.type variadic,@function
variadic:
  leaq 8(%rsp), %r11
  cmpq %fs:0x70, %rsp
  jae 1f
  callq __morestack
  retq
  leaq 24(%rbp), %r11
1:
  callq non_split
  retq
.size variadic, .-variadic

.section .note.GNU-split-stack,"",@progbits

#--- b.s
.globl non_split
.type non_split,@function
non_split:
  retq
