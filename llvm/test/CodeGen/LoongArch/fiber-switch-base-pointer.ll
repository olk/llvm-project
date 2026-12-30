; RUN: llc < %s -mtriple=loongarch64-linux-gnu -O2 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -O2 -mattr=+relax -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -O2 -filetype=obj -o %t.o && llvm-objdump -d %t.o | FileCheck %s --check-prefix=OBJ
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -O2 -mattr=+relax -filetype=obj -o %t.relax.o && llvm-readobj -r %t.relax.o | FileCheck %s --check-prefix=RELOC
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -O2 -mattr=-relax -filetype=obj -o %t.norelax.o && llvm-readobj -r %t.norelax.o | FileCheck %s --check-prefix=NORELOC

; A function with a dynamic alloca and an over-aligned local addresses its
; local variables with its base pointer, s8 (r31). The switch saves s8 in word
; 3 of the state and the code at which the fiber continues reads it back.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @use(ptr, ptr)

define void @base_pointer(i32 %n, ptr %to) nounwind {
; ASM-LABEL: base_pointer:
; ASM:       move $s8, $sp
; ASM:       pcalau12i $t0, %pc_hi20(.Lfiber_resume0)
; ASM-NEXT:  addi.d $t0, $t0, %pc_lo12(.Lfiber_resume0)
; ASM-NEXT:  st.d $sp, $a2, 0
; ASM-NEXT:  st.d $fp, $a2, 8
; ASM-NEXT:  st.d $t0, $a2, 16
; ASM-NEXT:  st.d $s8, $a2, 24
; ASM-NEXT:  ld.d $t1, $a0, 16
; ASM-NEXT:  ld.d $fp, $a0, 8
; ASM-NEXT:  ld.d $sp, $a0, 0
; ASM-NEXT:  move $ra, $zero
; ASM-NEXT:  jr $t1
; ASM-NEXT:  .Lfiber_resume0:
; ASM-NEXT:  ld.d $s8, $a0, 24
; ASM-NEXT:  addi.d $a0, $s8, 64
; ASM-NEXT:  ld.d $a1, $s8, 8
;
; OBJ-LABEL: <base_pointer>:
; OBJ:       move $s8, $sp
; OBJ:       pcalau12i $t0, 0x0
; OBJ-NEXT:  addi.d $t0, $t0, 0x0
; OBJ-NEXT:  st.d $sp, $a2, 0x0
; OBJ-NEXT:  st.d $fp, $a2, 0x8
; OBJ-NEXT:  st.d $t0, $a2, 0x10
; OBJ-NEXT:  st.d $s8, $a2, 0x18
; OBJ-NEXT:  ld.d $t1, $a0, 0x10
; OBJ-NEXT:  ld.d $fp, $a0, 0x8
; OBJ-NEXT:  ld.d $sp, $a0, 0x0
; OBJ-NEXT:  move $ra, $zero
; OBJ-NEXT:  jr $t1
; OBJ:       ld.d $s8, $a0, 0x18
; OBJ-NEXT:  addi.d $a0, $s8, 0x40
; OBJ-NEXT:  ld.d $a1, $s8, 0x8
entry:
  %vla = alloca i32, i32 %n, align 16
  %buf = alloca [128 x i8], align 64
  call void @use(ptr %buf, ptr %vla)
  %from = alloca [6 x ptr], align 8
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  call void @use(ptr %buf, ptr %vla)
  ret void
}

; RELOC: R_LARCH_PCALA_HI20 .L{{[^ ]*}} 0x0
; RELOC-NEXT: R_LARCH_RELAX - 0x0
; RELOC-NEXT: R_LARCH_PCALA_LO12 .L{{[^ ]*}} 0x0
; RELOC-NEXT: R_LARCH_RELAX - 0x0
;
; NORELOC: Relocations [
; NORELOC-NOT: R_LARCH_RELAX
