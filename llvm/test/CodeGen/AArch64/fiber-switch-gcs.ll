; RUN: llc < %s -mtriple=aarch64-linux-gnu -mattr=+gcs -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=aarch64-linux-gnu -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=aarch64-linux-gnu -filetype=obj -o /dev/null

; With guarded control stacks, a switch changes the stack of the fiber and
; saves the token of its own stack in word 5 of its state. A jump only changes
; the stack, because the fiber does not continue. The code is also emitted on
; processors without GCS: CHKFEAT decides at run time.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) nounwind {
; CHECK-LABEL: switch:
; CHECK:       mov x16, #1
; CHECK-NEXT:  hint #40
; CHECK-NEXT:  cbnz x16, .Lfiber_no_gcs{{[0-9]+}}
; CHECK-NEXT:  ldr x16, [x0, #40]
; CHECK-NEXT:  gcsss1 x16
; CHECK-NEXT:  gcsss2 x17
; CHECK-NEXT:  str x17, [x2, #40]
; CHECK-NEXT:  .Lfiber_no_gcs{{[0-9]+}}:
; CHECK-NEXT:  adr x16, .Lfiber_resume0
; CHECK-NEXT:  mov x17, sp
; CHECK-NEXT:  stp x17, x29, [x2]
; CHECK-NEXT:  stp x16, x19, [x2, #16]
; CHECK-NEXT:  ldp x17, x29, [x0]
; CHECK-NEXT:  ldr x16, [x0, #16]
; CHECK-NEXT:  mov x30, xzr
; CHECK-NEXT:  mov sp, x17
; CHECK-NEXT:  br x16
; CHECK-NEXT: .Lfiber_resume0:
; CHECK-NEXT:  ldr x19, [x0, #24]
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump(ptr %to, ptr %value) nounwind {
; CHECK-LABEL: jump:
; CHECK:       mov x16, #1
; CHECK-NEXT:  hint #40
; CHECK-NEXT:  cbnz x16, .Lfiber_no_gcs{{[0-9]+}}
; CHECK-NEXT:  ldr x16, [x0, #40]
; CHECK-NEXT:  gcsss1 x16
; CHECK-NEXT:  gcsss2 x17
; CHECK-NEXT:  .Lfiber_no_gcs{{[0-9]+}}:
; CHECK-NEXT:  ldp x17, x29, [x0]
; CHECK-NEXT:  ldr x16, [x0, #16]
; CHECK-NEXT:  mov x30, xzr
; CHECK-NEXT:  mov sp, x17
; CHECK-NEXT:  br x16
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

!llvm.module.flags = !{!0}
!0 = !{i32 8, !"guarded-control-stack", i32 2}
