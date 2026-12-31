; RUN: llc < %s -mtriple=aarch64-linux-gnu -O2 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=aarch64-linux-gnu -O2 -mattr=+sve -verify-machineinstrs | FileCheck %s --check-prefix=SVE
; RUN: llc < %s -mtriple=arm64-apple-macosx11.0.0 -O2 -verify-machineinstrs | FileCheck %s --check-prefix=MACOS

; A switch preserves only x19 and x29. Values that are live across it are on
; the stack, and the callee-saved vector registers are clobbered. macOS reserves
; x29 for the frame pointer.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define i64 @integers(ptr %from, ptr %to, i64 %a, i64 %b, i64 %c, i64 %d, i64 %e, i64 %f) nounwind {
; CHECK-LABEL: integers:
; CHECK:       stp x2, x5, [sp]
; CHECK:       mov x29, x3
; CHECK:       mov x19, x4
; CHECK:       stp x6, x7, [sp, #16]
; CHECK:       stp x17, x29, [x2]
; CHECK:       stp x16, x19, [x2, #16]
; CHECK:       br x16
; CHECK-NEXT:  .Lfiber_resume0:
; CHECK-NEXT:  ldr x19, [x0, #24]
; CHECK:       ldp x9, x8, [sp]
; CHECK:       mul x8, x19, x8
; CHECK:       madd x8, x9, x29, x8
; CHECK:       ret
;
; MACOS-LABEL: integers:
; MACOS-DAG:   stp x2, x5, [sp, #16]
; MACOS-DAG:   stp x6, x7, [sp, #32]
; MACOS-DAG:   str x4, [sp, #8]
; MACOS-DAG:   mov x19, x3
; MACOS-NOT:   mov x29
; MACOS:       stp x17, x29, [x2]
; MACOS-NEXT:  stp x16, x19, [x2, #16]
; MACOS:       br x16
; MACOS-NEXT:  Lfiber_resume0:
; MACOS-NEXT:  ldr x19, [x0, #24]
; MACOS-DAG:   ldp x8, x10, [sp, #24]
; MACOS-DAG:   ldp x11, x9, [sp, #8]
; MACOS:       ret
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %ab = mul i64 %a, %b
  %cd = mul i64 %c, %d
  %ef = mul i64 %e, %f
  %s1 = add i64 %ab, %cd
  %s2 = add i64 %s1, %ef
  ret i64 %s2
}

define <vscale x 4 x i32> @sve(ptr %from, ptr %to, <vscale x 4 x i32> %a) nounwind "target-features"="+sve" {
; SVE-LABEL: sve:
; SVE:       str z23, [sp, #2, mul vl]
; SVE:       str z8, [sp, #17, mul vl]
; SVE:       add z1.s, z0.s, z0.s
; SVE:       str z0, [sp]
; SVE:       str z1, [sp, #1, mul vl]
; SVE:       adr x16, .Lfiber_resume1
; SVE:       br x16
; SVE-NEXT:  .Lfiber_resume1:
; SVE-NEXT:  ldr x19, [x0, #24]
; SVE-NEXT:  ldr z0, [sp, #1, mul vl]
; SVE-NEXT:  ldr z1, [sp]
; SVE-NEXT:  add z0.s, z0.s, z1.s
  %b = add <vscale x 4 x i32> %a, %a
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %c = add <vscale x 4 x i32> %b, %a
  ret <vscale x 4 x i32> %c
}
