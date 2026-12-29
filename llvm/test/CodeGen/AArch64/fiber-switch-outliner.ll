; RUN: llc < %s -mtriple=aarch64-linux-gnu -enable-machine-outliner=always -verify-machineinstrs | FileCheck %s

; A call of an outlined function would change the stack pointer that the switch
; saves. The outliner skips the call pseudo of the switch.

@global = external global [8 x i32]

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define ptr @f1(ptr %from, ptr %to, i32 %x) nounwind {
; CHECK-LABEL: f1:
; CHECK:       adr x16, .Lfiber_resume0
; CHECK:       mov x17, sp
; CHECK:       stp x17, x29, [x2]
; CHECK:       stp x16, x19, [x2, #16]
; CHECK:       br x16
; CHECK-NEXT:  .Lfiber_resume0:
; CHECK-NEXT:  ldr x19, [x0, #24]
  store volatile i32 %x, ptr @global
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  store volatile i32 1, ptr @global
  store volatile i32 2, ptr @global
  store volatile i32 3, ptr @global
  store volatile i32 4, ptr @global
  store volatile i32 5, ptr @global
  ret ptr %result
}

define ptr @f2(ptr %from, ptr %to, i32 %x) nounwind {
; CHECK-LABEL: f2:
; CHECK:       adr x16, .Lfiber_resume1
; CHECK:       mov x17, sp
; CHECK:       stp x17, x29, [x2]
; CHECK:       stp x16, x19, [x2, #16]
; CHECK:       br x16
; CHECK-NEXT:  .Lfiber_resume1:
; CHECK-NEXT:  ldr x19, [x0, #24]
  %y = add i32 %x, 1
  store volatile i32 %y, ptr @global
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  store volatile i32 1, ptr @global
  store volatile i32 2, ptr @global
  store volatile i32 3, ptr @global
  store volatile i32 4, ptr @global
  store volatile i32 5, ptr @global
  ret ptr %result
}

; CHECK:       OUTLINED_FUNCTION_0:
