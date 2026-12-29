; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -O2 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+v -O2 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+relax -O2 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,-relax -O2 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -O2 -filetype=obj -o %t.o && llvm-objdump -d %t.o | FileCheck %s --check-prefix=OBJ
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+v -O2 -filetype=obj -o %t.v.o && llvm-objdump -d %t.v.o | FileCheck %s --check-prefix=OBJ
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+relax -O2 -filetype=obj -o %t.relax.o && llvm-readobj -r %t.relax.o | FileCheck %s --check-prefix=RELOC
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,-relax -O2 -filetype=obj -o %t.norelax.o && llvm-readobj -r %t.norelax.o | FileCheck %s --check-prefix=NORELOC

; A switch preserves only s0 and s1. Values that are live across it are kept in
; those two registers or on the stack, and the callee-saved vector registers
; are clobbered.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define i64 @integers(ptr %from, ptr %to, i64 %a, i64 %b, i64 %c, i64 %d, i64 %e, i64 %f) nounwind {
; ASM-LABEL: integers:
; ASM:       sd a7, 32(sp)
; ASM-NEXT:  sd a6, 24(sp)
; ASM-NEXT:  sd a5, 16(sp)
; ASM-NEXT:  sd a4, 8(sp)
; ASM-NEXT:  mv s0, a2
; ASM-NEXT:  mv a2, a0
; ASM-NEXT:  mv a0, a1
; ASM-NEXT:  mv a1, a2
; ASM-NEXT:  mv s1, a3
; ASM-NEXT:  .Lpcrel_hi0:
; ASM-NEXT:    auipc t0, %pcrel_hi(.Lfiber_resume0)
; ASM-NEXT:    addi t0, t0, %pcrel_lo(.Lpcrel_hi0)
; ASM-NEXT:    sd t0, 16(a2)
; ASM-NEXT:    sd sp, 0(a2)
; ASM-NEXT:    sd s0, 8(a2)
; ASM-NEXT:    sd s1, 24(a2)
; ASM-NEXT:    ld t2, 16(a0)
; ASM-NEXT:    ld s0, 8(a0)
; ASM-NEXT:    ld sp, 0(a0)
; ASM-NEXT:    li ra, 0
; ASM-NEXT:    jr t2
; ASM-NEXT:  .Lfiber_resume0:
; ASM-NEXT:    ld s1, 24(a0)
; ASM-NEXT:    mul a0, s0, s1
; ASM-NEXT:    ld a1, 16(sp)
; ASM-NEXT:    ld a2, 8(sp)
; ASM-NEXT:    mul a1, a2, a1
; ASM-NEXT:    ld a2, 32(sp)
; ASM-NEXT:    ld a3, 24(sp)
; ASM-NEXT:    mul a2, a3, a2
; ASM-NEXT:    add a0, a0, a1
; ASM-NEXT:    add a0, a0, a2
;
; OBJ-LABEL: <integers>:
; OBJ:       sd a7, 0x20(sp)
; OBJ-NEXT:  sd a6, 0x18(sp)
; OBJ-NEXT:  sd a5, 0x10(sp)
; OBJ-NEXT:  sd a4, 0x8(sp)
; OBJ-NEXT:  mv s0, a2
; OBJ-NEXT:  mv a2, a0
; OBJ-NEXT:  mv a0, a1
; OBJ-NEXT:  mv a1, a2
; OBJ-NEXT:  mv s1, a3
; OBJ-NEXT:  auipc t0, 0x0
; OBJ-NEXT:  addi t0, t0, 0x{{[0-9a-f]+}}
; OBJ-NEXT:  sd t0, 0x10(a2)
; OBJ-NEXT:  sd sp, 0x0(a2)
; OBJ-NEXT:  sd s0, 0x8(a2)
; OBJ-NEXT:  sd s1, 0x18(a2)
; OBJ-NEXT:  ld t2, 0x10(a0)
; OBJ-NEXT:  ld s0, 0x8(a0)
; OBJ-NEXT:  ld sp, 0x0(a0)
; OBJ-NEXT:  li ra, 0x0
; OBJ-NEXT:  jr t2
; OBJ-NEXT:  ld s1, 0x18(a0)
; OBJ-NEXT:  mul a0, s0, s1
; OBJ-NEXT:  ld a1, 0x10(sp)
; OBJ-NEXT:  ld a2, 0x8(sp)
; OBJ-NEXT:  mul a1, a2, a1
; OBJ-NEXT:  ld a2, 0x20(sp)
; OBJ-NEXT:  ld a3, 0x18(sp)
; OBJ-NEXT:  mul a2, a3, a2
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %ab = mul i64 %a, %b
  %cd = mul i64 %c, %d
  %ef = mul i64 %e, %f
  %s1 = add i64 %ab, %cd
  %s2 = add i64 %s1, %ef
  ret i64 %s2
}

define double @floats(ptr %from, ptr %to, double %a, double %b, double %c, double %d) nounwind {
; ASM-LABEL: floats:
; ASM:       fsd fa3, 32(sp)
; ASM-NEXT:  fsd fa2, 24(sp)
; ASM-NEXT:  fsd fa1, 16(sp)
; ASM-NEXT:  mv a2, a0
; ASM-NEXT:  mv a0, a1
; ASM-NEXT:  mv a1, a2
; ASM-NEXT:  fsd fa0, 8(sp)
; ASM-NEXT:  .Lpcrel_hi1:
; ASM-NEXT:    auipc t0, %pcrel_hi(.Lfiber_resume1)
; ASM-NEXT:    addi t0, t0, %pcrel_lo(.Lpcrel_hi1)
; ASM-NEXT:    sd t0, 16(a2)
; ASM-NEXT:    sd sp, 0(a2)
; ASM-NEXT:    sd s0, 8(a2)
; ASM-NEXT:    sd s1, 24(a2)
; ASM-NEXT:    ld t2, 16(a0)
; ASM-NEXT:    ld s0, 8(a0)
; ASM-NEXT:    ld sp, 0(a0)
; ASM-NEXT:    li ra, 0
; ASM-NEXT:    jr t2
; ASM-NEXT:  .Lfiber_resume1:
; ASM-NEXT:    ld s1, 24(a0)
; ASM-NEXT:    fld fa5, 16(sp)
; ASM-NEXT:    fld fa4, 8(sp)
; ASM-NEXT:    fmul.d fa5, fa4, fa5
; ASM-NEXT:    fld fa4, 32(sp)
; ASM-NEXT:    fld fa3, 24(sp)
; ASM-NEXT:    fmul.d fa4, fa3, fa4
; ASM-NEXT:    fadd.d fa0, fa5, fa4
;
; OBJ-LABEL: <floats>:
; OBJ:       fsd fa3, 0x20(sp)
; OBJ-NEXT:  fsd fa2, 0x18(sp)
; OBJ-NEXT:  fsd fa1, 0x10(sp)
; OBJ-NEXT:  mv a2, a0
; OBJ-NEXT:  mv a0, a1
; OBJ-NEXT:  mv a1, a2
; OBJ-NEXT:  fsd fa0, 0x8(sp)
; OBJ-NEXT:  auipc t0, 0x0
; OBJ-NEXT:  addi t0, t0, 0x{{[0-9a-f]+}}
; OBJ-NEXT:  sd t0, 0x10(a2)
; OBJ-NEXT:  sd sp, 0x0(a2)
; OBJ-NEXT:  sd s0, 0x8(a2)
; OBJ-NEXT:  sd s1, 0x18(a2)
; OBJ-NEXT:  ld t2, 0x10(a0)
; OBJ-NEXT:  ld s0, 0x8(a0)
; OBJ-NEXT:  ld sp, 0x0(a0)
; OBJ-NEXT:  li ra, 0x0
; OBJ-NEXT:  jr t2
; OBJ-NEXT:  ld s1, 0x18(a0)
; OBJ-NEXT:  fld fa5, 0x10(sp)
; OBJ-NEXT:  fld fa4, 0x8(sp)
; OBJ-NEXT:  fmul.d fa5, fa4, fa5
; OBJ-NEXT:  fld fa4, 0x20(sp)
; OBJ-NEXT:  fld fa3, 0x18(sp)
; OBJ-NEXT:  fmul.d fa4, fa3, fa4
; OBJ-NEXT:  fadd.d fa0, fa5, fa4
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %ab = fmul double %a, %b
  %cd = fmul double %c, %d
  %s = fadd double %ab, %cd
  ret double %s
}

; RELOC: R_RISCV_PCREL_HI20 .L{{[^ ]*}} 0x0
; RELOC-NEXT: R_RISCV_RELAX - 0x0
; RELOC-NEXT: R_RISCV_PCREL_LO12_I .Lpcrel_hi{{[0-9]+}} 0x0
; RELOC-NEXT: R_RISCV_RELAX - 0x0
; RELOC: R_RISCV_PCREL_HI20 .L{{[^ ]*}} 0x0
; RELOC-NEXT: R_RISCV_RELAX - 0x0
; RELOC-NEXT: R_RISCV_PCREL_LO12_I .Lpcrel_hi{{[0-9]+}} 0x0
; RELOC-NEXT: R_RISCV_RELAX - 0x0
;
; NORELOC: Relocations [
; NORELOC-NOT: R_RISCV
