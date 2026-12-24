# REQUIRES: x86

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=i386 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=i386 b.s -o b.o
# RUN: llvm-mc -filetype=obj -triple=i386 runtime.s -o runtime.o
# RUN: llvm-mc -filetype=obj -triple=i386 unknown.s -o unknown.o
# RUN: llvm-mc -filetype=obj -triple=i386 variadic.s -o variadic.o

# RUN: ld.lld a.o b.o runtime.o @args -o out
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out | FileCheck %s --check-prefixes=CHECK,DEFAULT
# RUN: ld.lld a.o b.o runtime.o @args --split-stack-adjust-size=4096 -o small
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex small | FileCheck %s --check-prefixes=CHECK,SMALL

## The checks of functions that call only split-stack code do not change.
# CHECK-LABEL: <calls_split>:
# CHECK-NEXT:    leal -512(%esp), %ecx
# CHECK-NEXT:    cmpl %gs:48, %ecx
# CHECK-NEXT:    jbe
# CHECK-NEXT:    calll {{.*}} <small>
# CHECK-NEXT:    retl
# CHECK:         calll {{.*}} <__morestack>

# CHECK-LABEL: <small>:
# CHECK-NEXT:    stc
# CHECK-NEXT:    leal (%esi), %esi
# CHECK-NEXT:    jbe
# CHECK-NEXT:    calll {{.*}} <non_split>
# CHECK-NEXT:    retl
# CHECK:         calll {{.*}} <__morestack_non_split>

# CHECK-LABEL: <small_endbr>:
# CHECK-NEXT:    endbr32
# CHECK-NEXT:    stc
# CHECK-NEXT:    leal (%esi), %esi
# CHECK-NEXT:    jbe
# CHECK:         calll {{.*}} <__morestack_non_split>

# CHECK-LABEL: <large_ecx>:
# DEFAULT-NEXT:  leal -1049088(%esp), %ecx
# SMALL-NEXT:    leal -4608(%esp), %ecx
# CHECK-NEXT:    cmpl %gs:48, %ecx
# CHECK-NEXT:    jbe
# CHECK:         calll {{.*}} <__morestack_non_split>

# CHECK-LABEL: <large_edx>:
# DEFAULT-NEXT:  leal -1049088(%esp), %edx
# SMALL-NEXT:    leal -4608(%esp), %edx
# CHECK-NEXT:    cmpl %gs:48, %edx
# CHECK-NEXT:    jbe
# CHECK:         calll {{.*}} <__morestack_non_split>

# CHECK-LABEL: <large_eax_endbr>:
# CHECK-NEXT:    endbr32
# DEFAULT-NEXT:  leal -1049088(%esp), %eax
# SMALL-NEXT:    leal -4608(%esp), %eax
# CHECK-NEXT:    cmpl %gs:48, %eax
# CHECK-NEXT:    jbe
# CHECK:         calll {{.*}} <__morestack_non_split>

## -mfentry and -fpatchable-function-entry= put code in front of the check.
# CHECK-LABEL: <fentry>:
# CHECK-NEXT:    calll {{.*}} <__fentry__>
# DEFAULT-NEXT:  leal -1049088(%esp), %ecx
# SMALL-NEXT:    leal -4608(%esp), %ecx
# CHECK:         calll {{.*}} <__morestack_non_split>

# CHECK-LABEL: <patchable>:
# CHECK-NEXT:    nop
# CHECK-NEXT:    nop
# CHECK-NEXT:    stc
# CHECK:         calll {{.*}} <__morestack_non_split>

## With -Os, GCC loads the address of the variadic arguments first.
# CHECK-LABEL: <variadic_size>:
# CHECK-NEXT:    leal 4(%esp), %ecx
# CHECK-NEXT:    stc
# CHECK:         calll {{.*}} <__morestack_non_split>

## This is not a check, but __stack_split_initialize in libgcc.
# CHECK-LABEL: <initialize>:
# CHECK-NEXT:    endbr32
# CHECK-NEXT:    leal -16000(%esp), %eax
# CHECK-NEXT:    movl %eax, %gs:48

# RUN: not ld.lld a.o b.o @args --split-stack-adjust-size=2147483137 -o /dev/null 2>&1 | FileCheck %s --check-prefix=OVERFLOW
# OVERFLOW: error: a.o:(function large_ecx: .text+{{.*}}): split-stack prologue adjustment overflows

# RUN: not ld.lld unknown.o b.o @args -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# UNKNOWN: error: unknown.o:(.text): unknown (with -fsplit-stack) calls non_split (without -fsplit-stack), but couldn't adjust its prologue

## __morestack_non_split looks for the leal of a variadic function behind the
## retl. If it does not skip the endbr32, or its code is not known, report an
## error.
# RUN: not ld.lld variadic.o b.o @args -o /dev/null 2>&1 | FileCheck %s --check-prefix=VARIADIC
# RUN: llvm-mc -filetype=obj -triple=i386 non-split.s -o old.o
# RUN: not ld.lld -e 0 variadic.o b.o old.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=VARIADIC
# VARIADIC:     error: variadic.o:(.text): variadic (with -fsplit-stack) calls code without -fsplit-stack, but __morestack_non_split does not support variadic functions with -fcf-protection=branch
# VARIADIC-NEXT:error: variadic.o:(.text): variadic_sret (with -fsplit-stack) calls code
# VARIADIC-NOT: error:

# RUN: llvm-mc -filetype=obj -triple=i386 --defsym=SKIP=1 non-split.s -o new.o
# RUN: ld.lld -e 0 variadic.o b.o new.o -o new
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex new | FileCheck %s --check-prefix=SKIP
# SKIP-LABEL: <variadic>:
# SKIP-NEXT:    endbr32
# SKIP-NEXT:    stc
# SKIP:         calll {{.*}} <__morestack_non_split>
# SKIP-NEXT:    retl
# SKIP-NEXT:    endbr32
# SKIP-NEXT:    leal 20(%ebp), %ecx
# SKIP-LABEL: <variadic_sret>:
# SKIP:         calll {{.*}} <__morestack_non_split>
# SKIP-NEXT:    retl $4
# SKIP-NEXT:    endbr32
# SKIP-NEXT:    leal 20(%ebp), %edx

#--- args
-e 0 --defsym __morestack=0x100 --defsym __morestack_non_split=0x200

#--- a.s
.macro body callee reg
  cmpl %gs:0x30, %\reg
  jbe 1f
  calll \callee
  retl
1:
  pushl $0
  pushl $512
  calll __morestack
  retl
.endm

.type calls_split,@function
calls_split:
  leal -512(%esp), %ecx
  body small ecx
.size calls_split, .-calls_split

.type small,@function
small:
  body non_split esp
.size small, .-small

.type small_endbr,@function
small_endbr:
  endbr32
  body non_split esp
.size small_endbr, .-small_endbr

.type large_ecx,@function
large_ecx:
  leal -512(%esp), %ecx
  body non_split ecx
.size large_ecx, .-large_ecx

.type large_edx,@function
large_edx:
  leal -512(%esp), %edx
  body non_split edx
.size large_edx, .-large_edx

.type large_eax_endbr,@function
large_eax_endbr:
  endbr32
  leal -512(%esp), %eax
  body non_split eax
.size large_eax_endbr, .-large_eax_endbr

.type fentry,@function
fentry:
  calll __fentry__
  leal -512(%esp), %ecx
  body non_split ecx
.size fentry, .-fentry

.type patchable,@function
patchable:
  nop
  nop
  body non_split esp
.size patchable, .-patchable

.type variadic_size,@function
variadic_size:
  leal 4(%esp), %ecx
  body non_split esp
.size variadic_size, .-variadic_size

.section .note.GNU-split-stack,"",@progbits

#--- b.s
.globl non_split, __fentry__
.type non_split,@function
non_split:
  retl

.type __fentry__,@function
__fentry__:
  retl

#--- runtime.s
.type initialize,@function
initialize:
  endbr32
  leal -16000(%esp), %eax
  movl %eax, %gs:0x30
  calll non_split
  retl
.size initialize, .-initialize

.section .note.GNU-split-stack,"",@progbits
.section .note.GNU-no-split-stack,"",@progbits

#--- variadic.s
.type variadic,@function
variadic:
  endbr32
  cmpl %gs:0x30, %esp
  jbe 1f
  leal 4(%esp), %ecx
2:
  calll non_split
  retl
1:
  pushl $0
  pushl $100
  calll __morestack
  retl
  endbr32
  leal 20(%ebp), %ecx
  jmp 2b
.size variadic, .-variadic

.type variadic_sret,@function
variadic_sret:
  endbr32
  cmpl %gs:0x30, %esp
  jbe 1f
  leal 4(%esp), %edx
2:
  calll non_split
  retl $4
1:
  pushl $4
  pushl $100
  calll __morestack
  retl $4
  endbr32
  leal 20(%ebp), %edx
  jmp 2b
.size variadic_sret, .-variadic_sret

.section .note.GNU-split-stack,"",@progbits

## A simplified version of the functions in libgcc. To skip the endbr32 in its
## caller, __morestack_non_split compares with it. The endbr32 in __morestack
## does not count.
#--- non-split.s
.globl __morestack_non_split, __morestack
.type __morestack_non_split,@function
__morestack_non_split:
  movl (%esp), %eax
.ifdef SKIP
  cmpw $0x0ff3, (%eax)
  jne 1f
  cmpw $0xfb1e, 2(%eax)
  jne 1f
  addl $4, %eax
1:
.endif
  cmpb $0x8d, (%eax)
  retl $8
.size __morestack_non_split, .-__morestack_non_split

.type __morestack,@function
__morestack:
  endbr32
  retl
.size __morestack, .-__morestack

.section .note.GNU-split-stack,"",@progbits
.section .note.GNU-no-split-stack,"",@progbits

#--- unknown.s
.type unknown,@function
unknown:
  pushl %ebp
  cmpl %gs:0x30, %esp
  jbe 1f
  calll non_split
  popl %ebp
  retl
1:
  calll __morestack
  retl
.size unknown, .-unknown

.section .note.GNU-split-stack,"",@progbits
