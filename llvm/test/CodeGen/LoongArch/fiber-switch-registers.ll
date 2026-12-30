; RUN: llc < %s -mtriple=loongarch64-linux-gnu -O2 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -mattr=+lsx -O2 -verify-machineinstrs | FileCheck %s

; A switch preserves only fp (r22) and the base pointer (r31). Values that are
; live across it are on the stack, and the callee-saved float and vector
; registers are clobbered.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define i64 @integers(ptr %from, ptr %to, i64 %a, i64 %b, i64 %c, i64 %d, i64 %e, i64 %f) nounwind {
; CHECK-LABEL: integers:
; CHECK:       st.d $a7, $sp, 32
; CHECK-NEXT:  st.d $a6, $sp, 24
; CHECK-NEXT:  st.d $a5, $sp, 16
; CHECK-NEXT:  st.d $a4, $sp, 8
; CHECK-NEXT:  move $fp, $a3
; CHECK-NEXT:  move $s8, $a2
; CHECK-NEXT:  move $a2, $a0
; CHECK-NEXT:  move $a0, $a1
; CHECK-NEXT:  move $a1, $a2
; CHECK:       jr $t1
; CHECK-NEXT:  .Lfiber_resume0:
; CHECK-NEXT:  ld.d $s8, $a0, 24
; CHECK-NEXT:  mul.d $a0, $s8, $fp
; CHECK-NEXT:  ld.d $a1, $sp, 16
; CHECK-NEXT:  ld.d $a2, $sp, 8
; CHECK-NEXT:  mul.d $a1, $a2, $a1
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %ab = mul i64 %a, %b
  %cd = mul i64 %c, %d
  %ef = mul i64 %e, %f
  %s1 = add i64 %ab, %cd
  %s2 = add i64 %s1, %ef
  ret i64 %s2
}

define float @floats(ptr %from, ptr %to, float %a, float %b, float %c, float %d) nounwind {
; CHECK-LABEL: floats:
; CHECK:       fst.s $fa3, $sp, 20
; CHECK-NEXT:  fst.s $fa2, $sp, 16
; CHECK-NEXT:  fst.s $fa1, $sp, 12
; CHECK-NEXT:  fst.s $fa0, $sp, 8
; CHECK:       jr $t1
; CHECK-NEXT:  .Lfiber_resume1:
; CHECK-NEXT:  ld.d $s8, $a0, 24
; CHECK-NEXT:  fld.s $fa0, $sp, 12
; CHECK-NEXT:  fld.s $fa1, $sp, 8
; CHECK-NEXT:  fadd.s $fa0, $fa1, $fa0
; CHECK-NEXT:  fld.s $fa1, $sp, 16
; CHECK-NEXT:  fadd.s $fa0, $fa0, $fa1
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %r1 = fadd float %a, %b
  %r2 = fadd float %r1, %c
  %r3 = fadd float %r2, %d
  ret float %r3
}

define <4 x i32> @lsx(ptr %from, ptr %to, <4 x i32> %a) nounwind "target-features"="+lsx" {
; CHECK-LABEL: lsx:
; CHECK:       vst $vr0, $sp, 16
; CHECK:       vadd.w $vr1, $vr0, $vr0
; CHECK-NEXT:  vst $vr1, $sp, 32
; CHECK:       jr $t1
; CHECK-NEXT:  .Lfiber_resume2:
; CHECK-NEXT:  ld.d $s8, $a0, 24
; CHECK-NEXT:  vld $vr0, $sp, 32
; CHECK-NEXT:  vld $vr1, $sp, 16
; CHECK-NEXT:  vadd.w $vr0, $vr0, $vr1
  %b = add <4 x i32> %a, %a
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %c = add <4 x i32> %b, %a
  ret <4 x i32> %c
}
