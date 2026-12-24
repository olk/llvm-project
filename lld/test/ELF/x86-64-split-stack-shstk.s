# REQUIRES: x86
## Versions of libgcc whose functions for split stacks do not support a shadow
## stack are marked as compatible all the same. Do not mark the output then.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=x86_64 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=x86_64 old.s -o old.o
# RUN: llvm-mc -filetype=obj -triple=x86_64 new.s -o new.o

# RUN: ld.lld a.o old.o -o old 2>&1 | count 0
# RUN: llvm-readelf -n old | FileCheck %s --check-prefix=IBT
# RUN: ld.lld a.o new.o -o new
# RUN: llvm-readelf -n new | FileCheck %s --check-prefix=SHSTK
# RUN: ld.lld -z shstk a.o old.o -o force
# RUN: llvm-readelf -n force | FileCheck %s --check-prefix=SHSTK

# RUN: ld.lld -z cet-report=warning a.o old.o -o report 2>&1 | FileCheck %s --check-prefix=WARN
# RUN: llvm-readelf -n report | FileCheck %s --check-prefix=IBT
# RUN: not ld.lld -z cet-report=error a.o old.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ERR
# RUN: ld.lld -z cet-report=error a.o new.o -o /dev/null 2>&1 | count 0

# RUN: llvm-mc -filetype=obj -triple=i386 --defsym=I386=1 a.s -o a32.o
# RUN: llvm-mc -filetype=obj -triple=i386 --defsym=I386=1 old.s -o old32.o
# RUN: llvm-mc -filetype=obj -triple=i386 --defsym=I386=1 new.s -o new32.o
# RUN: ld.lld a32.o old32.o -o old32
# RUN: llvm-readelf -n old32 | FileCheck %s --check-prefix=IBT
# RUN: ld.lld a32.o new32.o -o new32
# RUN: llvm-readelf -n new32 | FileCheck %s --check-prefix=SHSTK

# IBT:   Properties: x86 feature: IBT{{$}}
# SHSTK: Properties: x86 feature: IBT, SHSTK{{$}}

# WARN:     warning: old.o: -z cet-report: __morestack does not support shadow stacks
# WARN-NOT: warning:
# ERR:      error: old.o: -z cet-report: __morestack does not support shadow stacks
# ERR-NOT:  error:

#--- a.s
.globl _start
.type _start,@function
_start:
  call __morestack
  ret
.size _start, .-_start

.section .note.GNU-split-stack,"",@progbits

.include "note.s"

## A simplified version of the functions in libgcc. The endbr64 is similar to a
## rdsspq, but does not count.
#--- old.s
.globl __morestack_non_split, __morestack
.type __morestack_non_split,@function
__morestack_non_split:
  endbr64
  ret
.size __morestack_non_split, .-__morestack_non_split

.type __morestack,@function
__morestack:
  ret
.size __morestack, .-__morestack

.section .note.GNU-split-stack,"",@progbits
.section .note.GNU-no-split-stack,"",@progbits

.include "note.s"

#--- new.s
.globl __morestack_non_split, __morestack
.type __morestack_non_split,@function
__morestack_non_split:
.ifdef I386
  rdsspd %eax
.else
  rdsspq %r11
.endif
  ret
.size __morestack_non_split, .-__morestack_non_split

.type __morestack,@function
__morestack:
  ret
.size __morestack, .-__morestack

.section .note.GNU-split-stack,"",@progbits
.section .note.GNU-no-split-stack,"",@progbits

.include "note.s"

#--- note.s
.section .note.gnu.property,"a",@note
.ifdef I386
.p2align 2
.long 4, 12, 5
.asciz "GNU"
.long 0xc0000002, 4, 3
.else
.p2align 3
.long 4, 16, 5
.asciz "GNU"
.long 0xc0000002, 4, 3, 0
.endif
