; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -O2 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+v -O2 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+relax -O2 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,-relax -O2 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -O2 -filetype=obj -o %t.o && llvm-objdump -d %t.o | FileCheck %s --check-prefix=OBJ
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+v -O2 -filetype=obj -o %t.v.o && llvm-objdump -d %t.v.o | FileCheck %s --check-prefix=OBJ
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+relax -O2 -filetype=obj -o %t.relax.o && llvm-readobj -r %t.relax.o | FileCheck %s --check-prefix=RELOC
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,-relax -O2 -filetype=obj -o %t.norelax.o && llvm-readobj -r %t.norelax.o | FileCheck %s --check-prefix=NORELOC

; A function with a dynamic alloca and an over-aligned local addresses its
; local variables with its base pointer, s1. The switch saves s1 in word 3 of
; the state and the code at which the fiber continues reads it back.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @use(ptr, ptr)

define void @base_pointer(i32 %n, ptr %to) nounwind {
; ASM-LABEL: base_pointer:
; ASM:       mv s1, sp
; ASM:       sd s1, 24(a2)
; ASM:       .Lfiber_resume0:
; ASM-NEXT:  ld s1, 24(a0)
; ASM-NEXT:  addi a0, s1, 64
; ASM-NEXT:  ld a1, 8(s1)
; ASM:       call use
;
; OBJ-LABEL: <base_pointer>:
; OBJ:       mv s1, sp
; OBJ:       sd s1, 0x18(a2)
; OBJ-NEXT:  ld t2, 0x10(a0)
; OBJ-NEXT:  ld s0, 0x8(a0)
; OBJ-NEXT:  ld sp, 0x0(a0)
; OBJ-NEXT:  li ra, 0x0
; OBJ-NEXT:  jr t2
; OBJ-NEXT:  ld s1, 0x18(a0)
; OBJ-NEXT:  addi a0, s1, 0x40
; OBJ-NEXT:  ld a1, 0x8(s1)
entry:
  %vla = alloca i32, i32 %n, align 16
  %buf = alloca [128 x i8], align 64
  call void @use(ptr %buf, ptr %vla)
  %from = alloca [6 x ptr], align 8
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  call void @use(ptr %buf, ptr %vla)
  ret void
}

; RELOC: R_RISCV_PCREL_HI20 .L{{[^ ]*}} 0x0
; RELOC-NEXT: R_RISCV_RELAX - 0x0
; RELOC-NEXT: R_RISCV_PCREL_LO12_I .Lpcrel_hi{{[0-9]+}} 0x0
; RELOC-NEXT: R_RISCV_RELAX - 0x0
;
; NORELOC: Relocations [
; NORELOC-NOT: R_RISCV_PCREL
