# REQUIRES: x86
## Position-dependent code can turn a function in a shared object into a PLT
## entry of the executable. Such a callee still counts as compiled without
## -fsplit-stack.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=x86_64 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=x86_64 b.s -o b.o
# RUN: ld.lld -shared b.o -o b.so
# RUN: ld.lld a.o b.so --defsym __morestack=0x100 --defsym __morestack_non_split=0x200 -o out
# RUN: llvm-readelf --dyn-syms out | FileCheck %s --check-prefix=SYM
# RUN: llvm-objdump -d --no-show-raw-insn out | FileCheck %s

## A nonzero value of an undefined symbol is the address of its PLT entry.
# SYM: {{0*[1-9a-f][0-9a-f]*}} 0 FUNC GLOBAL DEFAULT UND ext

# CHECK-LABEL: <caller>:
# CHECK-NEXT:    stc
# CHECK:         callq {{.*}} <__morestack_non_split>

#--- a.s
.globl _start
_start:
  movl $ext, %eax

.type caller,@function
caller:
  cmpq %fs:0x70, %rsp
  jbe 1f
  callq ext
  retq
1:
  callq __morestack
  retq
.size caller, .-caller

.section .note.GNU-split-stack,"",@progbits

#--- b.s
.globl ext
.type ext,@function
ext:
  retq
