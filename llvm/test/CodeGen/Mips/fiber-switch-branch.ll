; RUN: llc < %s -mtriple=mipsel-linux-gnu -enable-shrink-wrap=false -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,STATIC
; RUN: llc < %s -mtriple=mips64-linux-gnuabi64 -enable-shrink-wrap=false -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,STATIC
; RUN: llc < %s -mtriple=mipsel-linux-gnu -relocation-model=pic -enable-shrink-wrap=false -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,PIC
; RUN: llc < %s -mtriple=mipsel-linux-gnu -enable-shrink-wrap=false -filetype=obj -o /dev/null
; RUN: llc < %s -mtriple=mips64-linux-gnuabi64 -enable-shrink-wrap=false -filetype=obj -o /dev/null
; RUN: llc < %s -mtriple=mipsel-linux-gnu -relocation-model=pic -enable-shrink-wrap=false -filetype=obj -o /dev/null

; A conditional branch reaches 128 KiB. Here this is not enough because of the 60
; bytes of a switch and the 24 bytes of a jump.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define void @over_switch(ptr %from, ptr %to, i32 %n) nounwind {
; CHECK-LABEL: over_switch:
; CHECK:       bnez ${{[0-9]+}}, {{.*}}BB0_[[SWITCH:[0-9]+]]
; CHECK-NEXT:  nop
; STATIC:      j {{.*}}BB0_[[EXIT:[0-9]+]]
; PIC:         lui $1, %hi($BB0_[[EXIT:[0-9]+]]-$BB0_{{[0-9]+}})
; PIC:         jr $1
; CHECK:       BB0_[[SWITCH]]:
; CHECK:       .space 131032
; CHECK:       bal {{.*}}fiber_pc0
; CHECK:       BB0_[[EXIT]]:
  %c = icmp eq i32 %n, 0
  br i1 %c, label %exit, label %switch

switch:
  call void asm sideeffect ".space 131032", ""()
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  br label %exit

exit:
  ret void
}

define void @over_jump(ptr %to, i32 %n) nounwind {
; CHECK-LABEL: over_jump:
; CHECK:       bnez ${{[0-9]+}}, {{.*}}BB1_[[JUMP:[0-9]+]]
; CHECK-NEXT:  nop
; STATIC:      j {{.*}}BB1_[[EXIT:[0-9]+]]
; PIC:         lui $1, %hi($BB1_[[EXIT:[0-9]+]]-$BB1_{{[0-9]+}})
; PIC:         jr $1
; CHECK:       BB1_[[JUMP]]:
; CHECK:       .space 131056
; CHECK:       jr $25
; CHECK:       BB1_[[EXIT]]:
  %c = icmp eq i32 %n, 0
  br i1 %c, label %exit, label %jump, !prof !0

jump:
  call void asm sideeffect ".space 131056", ""()
  call void @llvm.fiber.jump(ptr %to, ptr null)
  unreachable

exit:
  ret void
}

!0 = !{!"branch_weights", i32 1, i32 1000}
