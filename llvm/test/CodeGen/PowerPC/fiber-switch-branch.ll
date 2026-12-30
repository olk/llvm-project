; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -enable-shrink-wrap=false -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -enable-shrink-wrap=false -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -enable-shrink-wrap=false -filetype=obj -o /dev/null
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -enable-shrink-wrap=false -filetype=obj -o /dev/null

; A conditional branch reaches 32 KiB. Here this is not enough because of the 68
; bytes of a switch and the 32 bytes of a jump.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define void @over_switch(ptr %from, ptr %to, i64 %n) nounwind {
; CHECK-LABEL: over_switch:
; CHECK:       bne cr0, .+8
; CHECK-NEXT:  b [[EXIT:.LBB0_[0-9]+]]
; CHECK:       .space 32700
; CHECK:       bcl 20, 31, .Lfiber_pc0
; CHECK:       [[EXIT]]:
  %c = icmp eq i64 %n, 0
  br i1 %c, label %exit, label %switch

switch:
  call void asm sideeffect ".space 32700", ""()
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  br label %exit

exit:
  ret void
}

define void @over_jump(ptr %to, i64 %n) nounwind {
; CHECK-LABEL: over_jump:
; CHECK:       bne cr0, .+8
; CHECK-NEXT:  b [[EXIT:.LBB1_[0-9]+]]
; CHECK:       .space 32732
; CHECK:       bctr
; CHECK:       [[EXIT]]:
  %c = icmp eq i64 %n, 0
  br i1 %c, label %exit, label %jump, !prof !0

jump:
  call void asm sideeffect ".space 32732", ""()
  call void @llvm.fiber.jump(ptr %to, ptr null)
  unreachable

exit:
  ret void
}

!0 = !{!"branch_weights", i32 1, i32 1000}
