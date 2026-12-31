; RUN: llc < %s -mtriple=aarch64-linux-gnu -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=aarch64-linux-gnu -O0 -global-isel -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=arm64-apple-macosx11.0.0 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=arm64-apple-macosx11.0.0 -O0 -global-isel -verify-machineinstrs | FileCheck %s

; A switch is not a call and does not change the floating-point environment.
; The state of the fiber to resume is in x0, the value and the result are in
; x1, and the state of this fiber is in x2. The code at the point at which a
; fiber continues reads the value of x19 from its own state.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) nounwind {
; CHECK-LABEL: switch:
; CHECK-NOT:   gcsss
; CHECK:       adr x16, [[RESUME:.?Lfiber_resume0]]
; CHECK-NEXT:  mov x17, sp
; CHECK-NEXT:  stp x17, x29, [x2]
; CHECK-NEXT:  stp x16, x19, [x2, #16]
; CHECK-NEXT:  ldp x17, x29, [x0]
; CHECK-NEXT:  ldr x16, [x0, #16]
; CHECK-NEXT:  mov x30, xzr
; CHECK-NEXT:  mov sp, x17
; CHECK-NEXT:  br x16
; CHECK-NEXT: [[RESUME]]:
; CHECK-NEXT:  ldr x19, [x0, #24]
; CHECK:       mov x0, x1
; CHECK:       ret
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump(ptr %to, ptr %value) nounwind {
; CHECK-LABEL: jump:
; CHECK-NOT:   Lfiber_resume
; CHECK-NOT:   gcsss
; CHECK:       ldp x17, x29, [x0]
; CHECK-NEXT:  ldr x16, [x0, #16]
; CHECK-NEXT:  mov x30, xzr
; CHECK-NEXT:  mov sp, x17
; CHECK-NEXT:  br x16
; CHECK-NOT:   ldr x19
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}
