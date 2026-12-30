; RUN: llc < %s -mtriple=loongarch64-linux-gnu -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -O0 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -target-abi lp64s -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -target-abi lp64f -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -mattr=+relax -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -mattr=-relax -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -filetype=obj -o %t.o && llvm-objdump -d %t.o | FileCheck %s --check-prefix=OBJ
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -mattr=+relax -filetype=obj -o %t.relax.o && llvm-readobj -r %t.relax.o | FileCheck %s --check-prefix=RELOC
; RUN: llc < %s -mtriple=loongarch64-linux-gnu -mattr=-relax -filetype=obj -o %t.norelax.o && llvm-readobj -r %t.norelax.o | FileCheck %s --check-prefix=NORELOC

; A switch is not a call and does not change the floating-point environment.
; The state of the fiber to resume is in a0, the value and the result are in
; a1, and the state of this fiber is in a2. The code at the point at which a
; fiber continues reads the value of s8 (r31), the base pointer, from its own
; state. GCC ignores word 3.
;
; The address at which a fiber continues is computed with a PC-relative pair
; and stored in word 2. The linked program runs on loongarch64 with lld.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) nounwind {
; ASM-LABEL: switch:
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
; ASM:       move $a0, $a1
;
; OBJ-LABEL: <switch>:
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
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump(ptr %to, ptr %value) nounwind {
; ASM-LABEL: jump:
; ASM-NOT:     .Lfiber_resume
; ASM:         ld.d $t1, $a0, 16
; ASM-NEXT:    ld.d $fp, $a0, 8
; ASM-NEXT:    ld.d $sp, $a0, 0
; ASM-NEXT:    move $ra, $zero
; ASM-NEXT:    jr $t1
; ASM-NOT:     ld.d $s8
;
; OBJ-LABEL: <jump>:
; OBJ-NOT:     ld.d $s8
; OBJ:         ld.d $t1, $a0, 0x10
; OBJ-NEXT:    ld.d $fp, $a0, 0x8
; OBJ-NEXT:    ld.d $sp, $a0, 0x0
; OBJ-NEXT:    move $ra, $zero
; OBJ-NEXT:    jr $t1
; OBJ-NOT:     ld.d $s8
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

; R_LARCH_PCALA_HI20 and R_LARCH_PCALA_LO12 with the relaxation relocations.
; Without linker relaxation there is no R_LARCH_RELAX.
; RELOC: R_LARCH_PCALA_HI20 .L{{[^ ]*}} 0x0
; RELOC-NEXT: R_LARCH_RELAX - 0x0
; RELOC-NEXT: R_LARCH_PCALA_LO12 .L{{[^ ]*}} 0x0
; RELOC-NEXT: R_LARCH_RELAX - 0x0
;
; NORELOC: Relocations [
; NORELOC-NOT: R_LARCH_RELAX
