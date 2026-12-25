; RUN: llc < %s -mtriple=x86_64-linux-gnu -verify-machineinstrs | FileCheck %s

; The instructions of a switch count towards the shadow of a stackmap, but the
; fiber must not continue in the shadow, which can be overwritten.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.experimental.stackmap(i64, i32, ...)

; CHECK-LABEL: test:
; CHECK:         movq $.Lfiber_resume0, 16(%rax)
; CHECK:         jmpq *16(%rdi)
; CHECK-NEXT:    nop
; CHECK:       .Lfiber_resume0:
; CHECK-NOT:     nop
; CHECK:         retq
define ptr @test(ptr %from, ptr %to, ptr %value) nounwind {
  tail call void (i64, i32, ...) @llvm.experimental.stackmap(i64 0, i32 50)
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}
