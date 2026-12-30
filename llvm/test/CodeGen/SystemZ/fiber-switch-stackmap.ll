; RUN: llc < %s -mtriple=s390x-linux-gnu -verify-machineinstrs | FileCheck %s

; The instructions of a switch count towards the shadow of a stackmap, but the
; fiber must not continue in the shadow, which can be overwritten.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.experimental.stackmap(i64, i32, ...)

; CHECK-LABEL: test:
; CHECK:       .Ltmp0:
; CHECK-NEXT:  bcr 0, %r0
; CHECK-NEXT:  lgr %r2, %r3
; CHECK-NEXT:  lgr %r3, %r4
; CHECK-NEXT:  lgr %r4, %r5
; CHECK-NEXT:  larl %r1, .Lfiber_resume0
; CHECK-NEXT:  stg %r15, 0(%r4)
; CHECK-NEXT:  stg %r11, 8(%r4)
; CHECK-NEXT:  stg %r1, 16(%r4)
; CHECK-NEXT:  stg %r12, 24(%r4)
; CHECK-NEXT:  stg %r13, 32(%r4)
; CHECK-NEXT:  lg %r5, 16(%r2)
; CHECK-NEXT:  lg %r11, 8(%r2)
; CHECK-NEXT:  lg %r12, 24(%r2)
; CHECK-NEXT:  lg %r13, 32(%r2)
; CHECK-NEXT:  lghi %r14, 0
; CHECK-NEXT:  lg %r15, 0(%r2)
; CHECK-NEXT:  br %r5
; CHECK-NEXT:  .Lfiber_resume0:
; CHECK-NEXT:  lgr %r2, %r3
; CHECK-NOT:   bcr 0, %r0
; CHECK:       lmg %r6, %r15, {{[0-9]+}}(%r15)
; CHECK-NEXT:  br %r14
define ptr @test(ptr %from, ptr %to, ptr %value) nounwind {
  tail call void (i64, i32, ...) @llvm.experimental.stackmap(i64 0, i32 86)
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}
