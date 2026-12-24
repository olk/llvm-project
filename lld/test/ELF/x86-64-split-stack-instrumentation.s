# REQUIRES: x86
## Instrumentation can put code in front of the split-stack check.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=x86_64 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=x86_64 b.s -o b.o
# RUN: ld.lld a.o b.o --defsym __morestack=0x100 --defsym __morestack_non_split=0x200 -o out
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out | FileCheck %s

## -mfentry
# CHECK-LABEL: <fentry>:
# CHECK-NEXT:    callq {{.*}} <__fentry__>
# CHECK-NEXT:    leaq -1049088(%rsp), %r11
# CHECK:         callq {{.*}} <__morestack_non_split>

## __fentry__ runs before the check, so it does not need more stack.
# CHECK-LABEL: <calls_only_fentry>:
# CHECK-NEXT:    callq {{.*}} <__fentry__>
# CHECK-NEXT:    leaq -512(%rsp), %r11
# CHECK:         callq {{.*}} <__morestack>

## -mfentry -fcf-protection=branch
# CHECK-LABEL: <endbr_fentry>:
# CHECK-NEXT:    endbr64
# CHECK-NEXT:    callq {{.*}} <__fentry__>
# CHECK-NEXT:    leaq -1049088(%rsp), %r11
# CHECK:         callq {{.*}} <__morestack_non_split>

## -mfentry -mnop-mcount and -fpatchable-function-entry=5
# CHECK-LABEL: <nop5>:
# CHECK-NEXT:    nopl 8(%rax,%rax)
# CHECK-NEXT:    leaq -1049088(%rsp), %r11
# CHECK:         callq {{.*}} <__morestack_non_split>

## -fpatchable-function-entry=43 with NOPs of all kinds
# CHECK-LABEL: <nops>:
# CHECK-NEXT:    nopw %cs:512(%rax,%rax)
# CHECK-NEXT:    nopl 512(%rax)
# CHECK-NEXT:    nopw 8(%rax,%rax)
# CHECK-NEXT:    nopl 8(%rax)
# CHECK-NEXT:    nopl (%rax)
# CHECK-NEXT:    nop
# CHECK-NEXT:    nop
# CHECK-NEXT:    leaq -1049088(%rsp), %r11
# CHECK:         callq {{.*}} <__morestack_non_split>

## -fxray-instrument
# CHECK-LABEL: <xray>:
# CHECK-NEXT:    jmp
# CHECK-NEXT:    nopw 512(%rax,%rax)
# CHECK-NEXT:    leaq -1049088(%rsp), %r11
# CHECK:         callq {{.*}} <__morestack_non_split>

#--- a.s
.macro body callee
  leaq -512(%rsp), %r11
  cmpq %fs:0x70, %r11
  jbe 1f
  callq \callee
  retq
1:
  callq __morestack
  retq
.endm

.globl _start
_start:
.type fentry,@function
fentry:
  callq __fentry__
  body non_split
.size fentry, .-fentry

.type calls_only_fentry,@function
calls_only_fentry:
  callq __fentry__
  body fentry
.size calls_only_fentry, .-calls_only_fentry

.type endbr_fentry,@function
endbr_fentry:
  endbr64
  callq __fentry__
  body non_split
.size endbr_fentry, .-endbr_fentry

.type nop5,@function
nop5:
  nopl 8(%rax,%rax)
  body non_split
.size nop5, .-nop5

.type nops,@function
nops:
  .byte 0x66, 0x66, 0x66, 0x66, 0x66
  nopw %cs:512(%rax,%rax)
  nopl 512(%rax)
  nopw 8(%rax,%rax)
  nopl 8(%rax)
  nopl (%rax)
  xchgw %ax, %ax
  nop
  body non_split
.size nops, .-nops

.type xray,@function
xray:
  jmp 1f
  nopw 512(%rax,%rax)
1:
  body non_split
.size xray, .-xray

.section .note.GNU-split-stack,"",@progbits

#--- b.s
.globl non_split, __fentry__
.type non_split,@function
non_split:
  retq

.type __fentry__,@function
__fentry__:
  retq
