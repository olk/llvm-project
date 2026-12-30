; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -mcpu=pwr8 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -mcpu=pwr8 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s

; The rounding mode belongs to the thread, so that another fiber can change it
; during the switch. The sum must be computed again.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define double @sum(ptr %from, ptr %to, double %a, double %b, ptr %p) nounwind strictfp {
; CHECK-LABEL: sum:
; CHECK:       xsadddp f0, f1, f2
; CHECK:       bcl 20, 31, .Lfiber_pc0
; CHECK:       .Lfiber_resume0:
; CHECK:       xsadddp f1,
  %x = call double @llvm.experimental.constrained.fadd.f64(double %a, double %b, metadata !"round.dynamic", metadata !"fpexcept.ignore") strictfp
  store double %x, ptr %p
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null) strictfp
  %y = call double @llvm.experimental.constrained.fadd.f64(double %a, double %b, metadata !"round.dynamic", metadata !"fpexcept.ignore") strictfp
  ret double %y
}
