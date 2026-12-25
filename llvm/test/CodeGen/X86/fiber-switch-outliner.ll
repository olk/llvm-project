; RUN: llc < %s -mtriple=x86_64-linux-gnu -enable-machine-outliner=always -verify-machineinstrs | FileCheck %s

; A call of an outlined function would change the stack pointer that the switch
; saves. Only the code around a switch can be outlined.

; CHECK-LABEL: f1:
; CHECK:         jmpq *16(%rdi)
; CHECK:         callq OUTLINED_FUNCTION_0
; CHECK-LABEL: f2:
; CHECK:         jmpq *16(%rdi)
; CHECK:         callq OUTLINED_FUNCTION_0
; CHECK-LABEL: OUTLINED_FUNCTION_0:
; CHECK-NOT:     jmpq
; CHECK:         retq
; CHECK-NOT:     jmpq

@global = external global [8 x i32]

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define ptr @f1(ptr %from, ptr %to, i32 %x) nounwind {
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
