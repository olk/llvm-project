# REQUIRES: x86
## Callees whose code is not known need more stack, like code compiled without
## -fsplit-stack: those that a resolver chooses, and undefined functions, which
## have no type.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=x86_64 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=x86_64 ifunc.s -o ifunc.o
# RUN: llvm-mc -filetype=obj -triple=x86_64 runtime.s -o runtime.o
# RUN: ld.lld a.o ifunc.o runtime.o -o out
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out | FileCheck %s
# RUN: ld.lld -shared a.o runtime.o -o out.so
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out.so | FileCheck %s

# CHECK-LABEL: <_start>:
# CHECK-NEXT:    stc
# CHECK:         callq {{.*}} <__morestack_non_split>

## The same holds for calls through the GOT.
# RUN: llvm-mc -filetype=obj -triple=x86_64 got.s -o got.o
# RUN: ld.lld got.o ifunc.o runtime.o -o got
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex got | FileCheck %s
# RUN: ld.lld -shared got.o runtime.o -o got.so
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex got.so | FileCheck %s

## Data in another shared library has a type.
# RUN: llvm-mc -filetype=obj -triple=x86_64 data.s -o data.o
# RUN: ld.lld -shared -soname=data.so data.o -o data.so
# RUN: ld.lld -shared got.o data.so runtime.o -o out2.so
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out2.so | FileCheck %s --check-prefix=SAME

# SAME-LABEL:  <_start>:
# SAME-NEXT:     cmpq %fs:112, %rsp
# SAME:          callq {{.*}} <__morestack>

## The address of a weak symbol that no file defines is 0, unless a shared
## library can define it.
# RUN: sed 's/^_start:/.weak callee; _start:/' got.s > weak.s
# RUN: llvm-mc -filetype=obj -triple=x86_64 weak.s -o weak.o
# RUN: ld.lld weak.o runtime.o -o weak
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex weak | FileCheck %s --check-prefix=SAME
# RUN: ld.lld -shared weak.o runtime.o -o weak.so
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex weak.so | FileCheck %s

## An undefined symbol without a type can also be data. So it is no error if the
## check of the function cannot be changed.
# RUN: llvm-mc -filetype=obj -triple=x86_64 fixed.s -o fixed.o
# RUN: ld.lld -shared fixed.o runtime.o -o fixed.so
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex fixed.so | FileCheck %s --check-prefix=FIXED

# FIXED-LABEL: <no_check>:
# FIXED-NEXT:    movq
# FIXED-NEXT:    jmp {{.*}} <callee@plt>
# FIXED-LABEL: <variadic>:
# FIXED-NEXT:    endbr64
# FIXED-NEXT:    cmpq %fs:112, %rsp
# FIXED:         callq {{.*}} <__morestack>
# FIXED:         cmpq %fs:112, %rsp
# FIXED:         callq {{.*}} <__morestack>

## It is an error for a function, also if the first reference is to data.
# RUN: llvm-mc -filetype=obj -triple=x86_64 callee.s -o callee.o
# RUN: not ld.lld -shared fixed.o callee.o runtime.o -o /dev/null 2>&1 | FileCheck %s --implicit-check-not=error: --check-prefix=ERROR

# ERROR-DAG: error: fixed.o:(.text): no_check (with -fsplit-stack) calls callee (without -fsplit-stack), but couldn't adjust its prologue
# ERROR-DAG: error: fixed.o:(.text): variadic (with -fsplit-stack) calls code without -fsplit-stack, but __morestack_non_split does not support variadic functions with -fcf-protection=branch
# ERROR-DAG: error: fixed.o:(.text.no_symbol): a function without a symbol (with -fsplit-stack) calls callee (without -fsplit-stack), so couldn't adjust its prologue

#--- a.s
.globl _start
.type _start,@function
_start:
  cmpq %fs:112, %rsp
  ja 1f
  callq __morestack
  retq
1:
  callq callee@PLT
  retq
.size _start, .-_start
.section .note.GNU-split-stack,"",@progbits

#--- got.s
.globl _start
.type _start,@function
_start:
  cmpq %fs:112, %rsp
  ja 1f
  callq __morestack
  retq
1:
  callq *callee@GOTPCREL(%rip)
  retq
.size _start, .-_start
.section .note.GNU-split-stack,"",@progbits

#--- data.s
.data
.globl callee
.type callee,@object
callee:
  .quad 0
.size callee, 8

#--- fixed.s
.globl no_check
.type no_check,@function
no_check:
  movq data@GOTPCREL(%rip), %rax
  jmp callee@PLT
.size no_check, .-no_check

.globl variadic
.type variadic,@function
variadic:
  endbr64
  cmpq %fs:112, %rsp
  leaq 8(%rsp), %r10
  jbe 1f
2:
  callq callee@PLT
  retq
1:
  callq __morestack
  retq
  endbr64
  leaq 24(%rbp), %r11
  movq %r11, %r10
  jmp 2b
.size variadic, .-variadic

## Code without a stack check and without a symbol is never an error.
.section .text.startup,"ax",@progbits
  callq callee@PLT

.section .text.no_symbol,"ax",@progbits
  cmpq %fs:112, %rsp
  ja 1f
  callq __morestack
  retq
1:
  callq callee@PLT
  retq
.section .note.GNU-split-stack,"",@progbits

#--- ifunc.s
.globl callee
.type callee,@gnu_indirect_function
callee:
  retq

#--- callee.s
.globl callee
.type callee,@function
callee:
  retq

#--- runtime.s
.globl __morestack
.hidden __morestack
.type __morestack,@function
__morestack:
  retq

.globl __morestack_non_split
.hidden __morestack_non_split
.type __morestack_non_split,@function
__morestack_non_split:
  retq
