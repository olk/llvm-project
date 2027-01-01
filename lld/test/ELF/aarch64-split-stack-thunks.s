# REQUIRES: aarch64
## lld adjusts split-stack functions before it creates range extension thunks,
## because calls of __morestack and of split-stack functions can need thunks.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=aarch64 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=aarch64 b.s -o b.o
# RUN: ld.lld -e 0 -T lds a.o b.o -o out
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out | FileCheck %s -DTHUNK=__AArch64AbsLongThunk
# RUN: ld.lld -shared -T lds a.o b.o -o out.so
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out.so | FileCheck %s -DTHUNK=__AArch64ADRPThunk

# CHECK-LABEL: <calls_split>:
# CHECK-NEXT:    sub x10, sp, #32{{$}}
# CHECK:         cmp x10, x16
# CHECK:         b {{.*}} <[[THUNK]]___morestack>
# CHECK-NEXT:    bl {{.*}} <[[THUNK]]_split>
# CHECK-LABEL: <gcc_calls_split>:
# CHECK:         cmp sp, x16
# CHECK:         b {{.*}} <[[THUNK]]___morestack>
# CHECK-NEXT:    bl {{.*}} <[[THUNK]]_split>
# CHECK-LABEL: <calls_non_split>:
# CHECK-NEXT:    sub x10, sp, #257, lsl #12
# CHECK:         cmp x10, x16
# CHECK:         b {{.*}} <[[THUNK]]___morestack>
# CHECK-NEXT:    bl {{.*}} <non_split>
# CHECK-LABEL: <gcc_calls_non_split>:
# CHECK:         cmn xzr, xzr
# CHECK:         b {{.*}} <[[THUNK]]___morestack_non_split>
# CHECK-NEXT:    bl {{.*}} <non_split>
# CHECK-LABEL: <__morestack_non_split>:
# CHECK:         br x16
# CHECK-NEXT:    b {{.*}} <[[THUNK]]___morestack>

## The thunks are indirect branches.
# RUN: ld.lld -e 0 -z force-bti -T lds a.o b.o -o out.bti 2>/dev/null
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out.bti | FileCheck %s --check-prefix=BTI
# BTI-LABEL: <__AArch64BTIThunk___morestack_non_split>:
# BTI-NEXT:    bti c
# BTI-NEXT:    b {{.*}} <__morestack_non_split>
# BTI-LABEL: <__AArch64BTIThunk___morestack>:
# BTI-NEXT:    bti c

#--- lds
SECTIONS {
  .near 0x10000 : { *(.near) }
  .text 0x10000000 : { *(.text) }
  .far 0x20000000 : { *(.far) }
}

#--- a.s
.section .near,"ax",@progbits
.macro func name, callee, cmp
.globl \name
.type \name,@function
\name:
  sub x10, sp, #32
  mrs x16, tpidr_el0
  ldr x16, [x16, #8]
  cmp \cmp, x16
  b.hs 1f
  adr x12, 1f
  b __morestack
1:
  bl \callee
  ret
.size \name, .-\name
.endm

func calls_split, split, x10
func gcc_calls_split, split, sp
func calls_non_split, non_split, x10
func gcc_calls_non_split, non_split, sp

.section .far,"ax",@progbits
.globl split
.hidden split
.type split,@function
split:
  ret

.section .note.GNU-split-stack,"",@progbits

#--- b.s
.section .near,"ax",@progbits
.globl non_split
.hidden non_split
.type non_split,@function
non_split:
  ret

.section .far,"ax",@progbits
.globl __morestack
.hidden __morestack
.type __morestack,@function
__morestack:
  ret
