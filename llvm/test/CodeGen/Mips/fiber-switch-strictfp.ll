; RUN: llc < %s -mtriple=mipsel-linux-gnu -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=mips64-linux-gnuabi64 -verify-machineinstrs | FileCheck %s

; The rounding mode belongs to the thread, so that another fiber can change it
; during the switch. The sum must be computed again.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define double @sum(double %a, double %b, ptr %p, ptr %from, ptr %to) nounwind strictfp {
; CHECK-LABEL: sum:
; CHECK:       add.d
; CHECK:       fiber_resume0:
; CHECK:       add.d $f0,
  %x = call double @llvm.experimental.constrained.fadd.f64(double %a, double %b, metadata !"round.dynamic", metadata !"fpexcept.ignore") strictfp
  store double %x, ptr %p
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null) strictfp
  %y = call double @llvm.experimental.constrained.fadd.f64(double %a, double %b, metadata !"round.dynamic", metadata !"fpexcept.ignore") strictfp
  ret double %y
}
