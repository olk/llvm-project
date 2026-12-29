; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -enable-machine-outliner=always -verify-machineinstrs | FileCheck %s

; A call of an outlined function would change the stack pointer that the switch
; saves. The outliner skips the call pseudo of the switch.

@global = external global [8 x i32]

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @f1(ptr %from, ptr %to, i32 %x) nounwind {
; CHECK-LABEL: f1:
; CHECK:       auipc t0, %pcrel_hi(.Lfiber_resume0)
; CHECK:       sd s1, 24(a2)
; CHECK:       jr t2
; CHECK-NEXT:  .Lfiber_resume0:
; CHECK-NEXT:    ld s1, 24(a0)
; CHECK:       tail OUTLINED_FUNCTION_0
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
; CHECK:       auipc t0, %pcrel_hi(.Lfiber_resume1)
; CHECK:       sd s1, 24(a2)
; CHECK:       jr t2
; CHECK-NEXT:  .Lfiber_resume1:
; CHECK-NEXT:    ld s1, 24(a0)
; CHECK:       tail OUTLINED_FUNCTION_0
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

define void @j1(ptr %to, ptr %value) nounwind {
; CHECK-LABEL: j1:
; CHECK:       ld t2, 16(a0)
; CHECK-NEXT:  ld s0, 8(a0)
; CHECK-NEXT:  ld sp, 0(a0)
; CHECK-NEXT:  li ra, 0
; CHECK-NEXT:  jr t2
  store volatile i32 1, ptr @global
  store volatile i32 2, ptr @global
  store volatile i32 3, ptr @global
  store volatile i32 4, ptr @global
  store volatile i32 5, ptr @global
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

define void @j2(ptr %to, ptr %value) nounwind {
; CHECK-LABEL: j2:
; CHECK:       ld t2, 16(a0)
; CHECK-NEXT:  ld s0, 8(a0)
; CHECK-NEXT:  ld sp, 0(a0)
; CHECK-NEXT:  li ra, 0
; CHECK-NEXT:  jr t2
  store volatile i32 1, ptr @global
  store volatile i32 2, ptr @global
  store volatile i32 3, ptr @global
  store volatile i32 4, ptr @global
  store volatile i32 5, ptr @global
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

; CHECK-LABEL: OUTLINED_FUNCTION_0:
; CHECK-NOT:   %pcrel_hi
; CHECK-NOT:   jr t2
