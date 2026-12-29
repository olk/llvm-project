; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+experimental-zicfilp -verify-machineinstrs | FileCheck %s

; The address at which a fiber continues is the target of an indirect jump.
; The jump through t2 (x7) with label zero needs no landing pad, so the
; continuation has none. A landing pad is emitted at the entry of a function.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) nounwind {
; CHECK-LABEL: switch:
; CHECK:       lpad 0
; CHECK:       jr t2
; CHECK-NEXT:  .Lfiber_resume0:
; CHECK-NEXT:    ld s1, 24(a0)
; CHECK:       ret
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump(ptr %to, ptr %value) nounwind {
; CHECK-LABEL: jump:
; CHECK:       lpad 0
; CHECK:       jr t2
; CHECK-NOT:   .Lfiber_resume
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

!llvm.module.flags = !{!0, !1}
!0 = !{i32 8, !"cf-protection-branch", i32 1}
!1 = !{i32 1, !"cf-branch-label-scheme", !"unlabeled"}
