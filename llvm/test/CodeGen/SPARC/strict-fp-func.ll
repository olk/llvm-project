; RUN: llc < %s -mtriple=sparc -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparcv9 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparcv9 -stop-after=finalize-isel | FileCheck %s --check-prefix=MIR

; A function can change the rounding mode in %fsr. In strictfp functions, a sum
; that depends on it must be computed again after a call.

declare i32 @fesetround(i32)

define void @call(double %a, double %b, ptr %p, ptr %q) nounwind strictfp {
; CHECK-LABEL: call:
; CHECK:         faddd
; CHECK:         call fesetround
; CHECK:         faddd
; CHECK:         ret
;
; MIR-LABEL: name: call
; MIR:       CALL @fesetround, {{.*}}implicit-def $fsr
  %x = call double @llvm.experimental.constrained.fadd.f64(double %a, double %b, metadata !"round.dynamic", metadata !"fpexcept.ignore") strictfp
  store double %x, ptr %p
  %r = call i32 @fesetround(i32 1) strictfp
  %y = call double @llvm.experimental.constrained.fadd.f64(double %a, double %b, metadata !"round.dynamic", metadata !"fpexcept.ignore") strictfp
  store double %y, ptr %q
  ret void
}

; The sum must not move out of the loop.

define void @loop(double %a, double %b, ptr %p, i32 %n) nounwind strictfp {
; CHECK-LABEL: loop:
; CHECK-NOT:     faddd
; CHECK:       .LBB1_1:
; CHECK:         call fesetround
; CHECK:         faddd
; CHECK:         .LBB1_1
entry:
  br label %loop

loop:
  %i = phi i32 [ 0, %entry ], [ %next, %loop ]
  %r = call i32 @fesetround(i32 %i) strictfp
  %x = call double @llvm.experimental.constrained.fadd.f64(double %a, double %b, metadata !"round.dynamic", metadata !"fpexcept.ignore") strictfp
  store volatile double %x, ptr %p
  %next = add i32 %i, 1
  %done = icmp eq i32 %next, %n
  br i1 %done, label %exit, label %loop

exit:
  ret void
}

define void @asm(double %a, double %b, ptr %p, ptr %q, ptr %fsr) nounwind strictfp {
; CHECK-LABEL: asm:
; CHECK:         faddd
; CHECK:         ld [{{.*}}], %fsr
; CHECK:         faddd
; CHECK:         ret
  %x = call double @llvm.experimental.constrained.fadd.f64(double %a, double %b, metadata !"round.dynamic", metadata !"fpexcept.ignore") strictfp
  store double %x, ptr %p
  call void asm sideeffect "ld [$0], %fsr", "r"(ptr %fsr) strictfp
  %y = call double @llvm.experimental.constrained.fadd.f64(double %a, double %b, metadata !"round.dynamic", metadata !"fpexcept.ignore") strictfp
  store double %y, ptr %q
  ret void
}
