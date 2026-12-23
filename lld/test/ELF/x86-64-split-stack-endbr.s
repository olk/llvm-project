# REQUIRES: x86
## Functions compiled with -fcf-protection=branch start with endbr64. The split
## stack check follows it.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=x86_64 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=x86_64 b.s -o b.o
# RUN: ld.lld a.o b.o --defsym __morestack=0x100 --defsym __morestack_non_split=0x200 -o out
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out | FileCheck %s

# RUN: llvm-mc -filetype=obj -triple=x86_64 variadic.s -o variadic.o
# RUN: not ld.lld variadic.o b.o --defsym __morestack=0x100 --defsym __morestack_non_split=0x200 -o /dev/null 2>&1 | \
# RUN:   FileCheck %s --check-prefix=VARIADIC

# CHECK-LABEL: <small>:
# CHECK-NEXT:    endbr64
# CHECK-NEXT:    stc
# CHECK-NEXT:    nopl (%rax,%rax)
# CHECK-NEXT:    jbe
# CHECK-NEXT:    callq {{.*}} <non_split>
# CHECK-NEXT:    retq
# CHECK-NEXT:    callq {{.*}} <__morestack_non_split>

# CHECK-LABEL: <large>:
# CHECK-NEXT:    endbr64
# CHECK-NEXT:    leaq -1049088(%rsp), %r11
# CHECK-NEXT:    cmpq %fs:112, %r11
# CHECK-NEXT:    jbe
# CHECK-NEXT:    callq {{.*}} <non_split>
# CHECK-NEXT:    retq
# CHECK-NEXT:    callq {{.*}} <__morestack_non_split>

## __morestack_non_split expects the leaq of a variadic function directly behind
## the retq.
# VARIADIC:     error: variadic.o:(.text): variadic (with -fsplit-stack) calls code without -fsplit-stack, but __morestack_non_split does not support variadic functions with -fcf-protection=branch
# VARIADIC-NOT: error:

#--- a.s
.globl _start, small, large
_start:
.type small,@function
small:
  endbr64
  cmpq %fs:0x70, %rsp
  jbe 1f
  callq non_split
  retq
1:
  callq __morestack
  retq
.size small, .-small

.type large,@function
large:
  endbr64
  leaq -512(%rsp), %r11
  cmpq %fs:0x70, %r11
  jbe 1f
  callq non_split
  retq
1:
  callq __morestack
  retq
.size large, .-large

.section .note.GNU-split-stack,"",@progbits

#--- variadic.s
.globl _start
_start:
.type variadic,@function
variadic:
  endbr64
  cmpq %fs:0x70, %rsp
  jbe 1f
  leaq 8(%rsp), %r11
2:
  callq non_split
  retq
1:
  callq __morestack
  retq
  endbr64
  leaq 24(%rbp), %r11
  jmp 2b
.size variadic, .-variadic

.section .note.GNU-split-stack,"",@progbits

#--- b.s
.globl non_split
.type non_split,@function
non_split:
  retq
