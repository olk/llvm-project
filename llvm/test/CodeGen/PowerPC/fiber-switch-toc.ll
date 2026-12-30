; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -mcpu=pwr8 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,TOC,V2
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -mcpu=pwr8 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,TOC
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -mcpu=pwr10 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,PCREL

; The code that resumes a fiber loads r2 for it, so that r2 has the same value
; before and behind a switch.

@g = external global i32

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

; r2 is the TOC pointer. The function does not have to save it.
define i32 @toc_pointer(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: toc_pointer:
; V2:          addis r2, r12, .TOC.-.Lfunc_gep0@ha
; V2-NEXT:     addi r2, r2, .TOC.-.Lfunc_gep0@l
; PCREL:       .localentry toc_pointer, 1
; CHECK-NOT:   std r2, {{[0-9]+}}(r1)
; CHECK:       bcl 20, 31, .Lfiber_pc0
; CHECK:       .Lfiber_resume0:
; CHECK-NEXT:  ld r30, 32(r3)
; CHECK-NOT:   ld r2,
; TOC:         addis [[GOT:r[0-9]+]], r2, .LC0@toc@ha
; TOC:         ld [[GOT]], .LC0@toc@l([[GOT]])
; PCREL:       pld [[GOT:r[0-9]+]], g@got@pcrel(0), 1
; CHECK:       lwz r3, 0([[GOT]])
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v = load i32, ptr @g
  ret i32 %v
}

; This function does not use the TOC, so that r2 is available for other values.
; It is preserved for the caller, except in functions that use pc-relative
; addresses.
define i64 @other_value(ptr %from, ptr %to, i64 %a, i64 %b, i64 %c, i64 %d) nounwind {
; CHECK-LABEL: other_value:
; TOC:         std r2, [[SLOT:[0-9]+]](r1)
; PCREL:       .localentry other_value, 1
; PCREL-NOT:   std r2, {{[0-9]+}}(r1)
; CHECK:       mr r2, r{{[5-8]}}
; CHECK:       bcl 20, 31, .Lfiber_pc1
; CHECK:       .Lfiber_resume1:
; CHECK-NEXT:  ld r30, 32(r3)
; CHECK:       {{mulld|maddld}} r{{[0-9]+}}, {{.*}}r2
; TOC:         ld r2, [[SLOT]](r1)
; CHECK:       blr
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %ab = mul i64 %a, %b
  %cd = mul i64 %c, %d
  %s = add i64 %ab, %cd
  ret i64 %s
}
