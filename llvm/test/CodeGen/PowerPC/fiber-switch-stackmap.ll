; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s

; The shadow of a stackmap can be overwritten. It ends in front of a switch: the
; fiber must not continue in the shadow.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.experimental.stackmap(i64, i32, ...)

; CHECK-LABEL: test:
; CHECK:         .Ltmp0:
; CHECK-NEXT:    nop
; CHECK-NEXT:    nop
; CHECK-NEXT:    nop
; CHECK-NEXT:    nop
; CHECK-NEXT:    nop
; CHECK-NEXT:    mr r3, r4
; CHECK-NEXT:    mr r4, r5
; CHECK-NEXT:    mr r5, r6
; CHECK-NEXT:    bcl 20, 31, .Lfiber_pc0
; CHECK-NEXT:    .Lfiber_pc0:
; CHECK-NEXT:    mflr r6
; CHECK-NEXT:    addi r6, r6, .Lfiber_resume0-.Lfiber_pc0
; CHECK-NEXT:    std r1, 0(r5)
; CHECK-NEXT:    std r31, 8(r5)
; CHECK-NEXT:    std r6, 16(r5)
; CHECK-NEXT:    std r2, 24(r5)
; CHECK-NEXT:    std r30, 32(r5)
; CHECK-NEXT:    ld r12, 16(r3)
; CHECK-NEXT:    ld r31, 8(r3)
; CHECK-NEXT:    ld r2, 24(r3)
; CHECK-NEXT:    li r0, 0
; CHECK-NEXT:    mtlr r0
; CHECK-NEXT:    mtctr r12
; CHECK-NEXT:    ld r1, 0(r3)
; CHECK-NEXT:    bctr
; CHECK-NEXT:    .Lfiber_resume0:
; CHECK-NEXT:    ld r30, 32(r3)
; CHECK-NOT:     nop
; CHECK:         blr
define ptr @test(ptr %from, ptr %to, ptr %value) nounwind {
  tail call void (i64, i32, ...) @llvm.experimental.stackmap(i64 0, i32 32)
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}
