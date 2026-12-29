; RUN: llc < %s -mtriple=aarch64-linux-gnu -mattr=+v8.5a -verify-machineinstrs | FileCheck %s

; The address at which a fiber continues is the target of an indirect branch,
; so it needs a BTI j. A function entry has a BTI c, which a branch through x16
; may enter.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @with_bti(ptr %from, ptr %to, ptr %value) nounwind "branch-target-enforcement" {
; CHECK-LABEL: with_bti:
; CHECK:       bti c
; CHECK-NOT:   bti j
; CHECK:       adr x16, .Lfiber_resume0
; CHECK:       mov x17, sp
; CHECK:       stp x17, x29, [x2]
; CHECK:       stp x16, x19, [x2, #16]
; CHECK:       ldp x17, x29, [x0]
; CHECK:       ldr x16, [x0, #16]
; CHECK:       mov x30, xzr
; CHECK:       mov sp, x17
; CHECK:       br x16
; CHECK-NEXT:  .Lfiber_resume0:
; CHECK-NEXT:  bti j
; CHECK-NEXT:  ldr x19, [x0, #24]
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump_with_bti(ptr %to, ptr %value) nounwind "branch-target-enforcement" {
; CHECK-LABEL: jump_with_bti:
; CHECK:       bti c
; CHECK-NOT:   bti j
; CHECK:       ldp x17, x29, [x0]
; CHECK-NEXT:  ldr x16, [x0, #16]
; CHECK-NEXT:  mov x30, xzr
; CHECK-NEXT:  mov sp, x17
; CHECK-NEXT:  br x16
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

define ptr @without_bti(ptr %from, ptr %to, ptr %value) nounwind {
; CHECK-LABEL: without_bti:
; CHECK-NOT:   bti c
; CHECK-NOT:   bti j
; CHECK:       adr x16, .Lfiber_resume1
; CHECK:       br x16
; CHECK-NEXT:  .Lfiber_resume1:
; CHECK-NEXT:  ldr x19, [x0, #24]
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}
