; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -mcpu=pwr8 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -mcpu=pwr10 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s

; A switch jumps through ctr, so that a loop with a switch cannot count there.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define void @around(ptr %from, ptr %to, i64 %n) nounwind {
; CHECK-LABEL: around:
; CHECK-NOT:   mtctr
; CHECK:       [[LOOP:.LBB0_[0-9]+]]:
; CHECK:       bcl 20, 31, .Lfiber_pc0
; CHECK:       mtctr r12
; CHECK:       .Lfiber_resume0:
; CHECK-NEXT:  ld r30, 32(r3)
; CHECK-NOT:   bdnz
; CHECK:       cmpldi
; CHECK-NEXT:  bc 12, gt, [[LOOP]]
entry:
  br label %loop

loop:
  %i = phi i64 [ 0, %entry ], [ %next, %loop ]
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %next = add nuw i64 %i, 1
  %done = icmp eq i64 %next, %n
  br i1 %done, label %exit, label %loop

exit:
  ret void
}

; PPCCTRLoops does not use ctr either if there is a definition in front of the
; loop.
define i64 @behind(ptr %from, ptr %to, ptr %p) nounwind {
; CHECK-LABEL: behind:
; CHECK:       bcl 20, 31, .Lfiber_pc1
; CHECK:       mtctr r12
; CHECK:       .Lfiber_resume1:
; CHECK-NEXT:  ld r30, 32(r3)
; CHECK-NOT:   mtctr
; CHECK:       [[LOOP:.LBB1_[0-9]+]]:
; CHECK-NOT:   bdnz
; CHECK:       cmpldi
; CHECK:       bc 12, gt, [[LOOP]]
entry:
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  br label %loop

loop:
  %i = phi i64 [ 0, %entry ], [ %next, %loop ]
  %s = phi i64 [ 0, %entry ], [ %sum, %loop ]
  %v = load volatile i64, ptr %p
  %sum = add i64 %s, %v
  %next = add nuw nsw i64 %i, 1
  %done = icmp eq i64 %next, 100000
  br i1 %done, label %exit, label %loop

exit:
  ret i64 %sum
}

define i64 @before(ptr %from, ptr %to, ptr %p) nounwind {
; CHECK-LABEL: before:
; CHECK:       mtctr r{{[0-9]+}}
; CHECK:       bdnz .LBB2_
; CHECK:       bcl 20, 31, .Lfiber_pc2
; CHECK:       mtctr r12
; CHECK:       .Lfiber_resume2:
; CHECK-NEXT:  ld r30, 32(r3)
entry:
  br label %loop

loop:
  %i = phi i64 [ 0, %entry ], [ %next, %loop ]
  %s = phi i64 [ 0, %entry ], [ %sum, %loop ]
  %v = load volatile i64, ptr %p
  %sum = add i64 %s, %v
  %next = add nuw nsw i64 %i, 1
  %done = icmp eq i64 %next, 100000
  br i1 %done, label %exit, label %loop

exit:
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  ret i64 %sum
}
