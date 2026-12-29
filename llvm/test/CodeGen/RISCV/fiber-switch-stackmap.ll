; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -verify-machineinstrs | FileCheck %s

; The instructions of a switch count towards the shadow of a stackmap, but the
; fiber must not continue in the shadow, which can be overwritten.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.experimental.stackmap(i64, i32, ...)

; CHECK-LABEL: test:
; CHECK:       nop
; CHECK:       .Lpcrel_hi0:
; CHECK-NEXT:    auipc t0, %pcrel_hi(.Lfiber_resume0)
; CHECK-NEXT:    addi t0, t0, %pcrel_lo(.Lpcrel_hi0)
; CHECK-NEXT:    sd t0, 16(a2)
; CHECK-NEXT:    sd sp, 0(a2)
; CHECK-NEXT:    sd s0, 8(a2)
; CHECK-NEXT:    sd s1, 24(a2)
; CHECK-NEXT:    ld t2, 16(a0)
; CHECK-NEXT:    ld s0, 8(a0)
; CHECK-NEXT:    ld sp, 0(a0)
; CHECK-NEXT:    li ra, 0
; CHECK-NEXT:    jr t2
; CHECK-NEXT:  .Lfiber_resume0:
; CHECK-NEXT:    ld s1, 24(a0)
; CHECK-NOT:     nop
; CHECK:         ret
define ptr @test(ptr %from, ptr %to, ptr %value) nounwind {
  tail call void (i64, i32, ...) @llvm.experimental.stackmap(i64 0, i32 50)
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}
