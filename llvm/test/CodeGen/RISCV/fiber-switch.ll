; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -target-abi lp64 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -target-abi lp64f -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+v -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+relax -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,-relax -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -filetype=obj -o %t.o && llvm-objdump -d %t.o | FileCheck %s --check-prefix=OBJ
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+v -filetype=obj -o %t.v.o && llvm-objdump -d %t.v.o | FileCheck %s --check-prefix=OBJ
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+relax -filetype=obj -o %t.relax.o && llvm-readobj -r %t.relax.o | FileCheck %s --check-prefix=RELOC
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+relax -filetype=obj -o %t.relax.o && llvm-objdump -d %t.relax.o | FileCheck %s --check-prefix=OBJ-RELAX
; RUN: llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,-relax -filetype=obj -o %t.norelax.o && llvm-readobj -r %t.norelax.o | FileCheck %s --check-prefix=NORELOC

; A switch is not a call and does not change the floating-point environment.
; The state of the fiber to resume is in a0, the value and the result are in
; a1, and the state of this fiber is in a2. The code at the point at which a
; fiber continues reads the value of s1 from its own state.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) nounwind {
; ASM-LABEL: switch:
; ASM:       .Lpcrel_hi0:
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
; ASM-NEXT:    mv a0, a1
; ASM:         ret
;
; OBJ-LABEL: <switch>:
; OBJ:       auipc t0, 0x0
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
;
; OBJ-RELAX-LABEL: <switch>:
; OBJ-RELAX:       auipc t0, 0x0
; OBJ-RELAX-NEXT:  mv t0, t0
; OBJ-RELAX-NEXT:  sd t0, 0x10(a2)
; OBJ-RELAX-NEXT:  sd sp, 0x0(a2)
; OBJ-RELAX-NEXT:  sd s0, 0x8(a2)
; OBJ-RELAX-NEXT:  sd s1, 0x18(a2)
; OBJ-RELAX-NEXT:  ld t2, 0x10(a0)
; OBJ-RELAX-NEXT:  ld s0, 0x8(a0)
; OBJ-RELAX-NEXT:  ld sp, 0x0(a0)
; OBJ-RELAX-NEXT:  li ra, 0x0
; OBJ-RELAX-NEXT:  jr t2
; OBJ-RELAX-NEXT:  ld s1, 0x18(a0)
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump(ptr %to, ptr %value) nounwind {
; ASM-LABEL: jump:
; ASM-NOT:     .Lfiber_resume
; ASM:         ld t2, 16(a0)
; ASM-NEXT:    ld s0, 8(a0)
; ASM-NEXT:    ld sp, 0(a0)
; ASM-NEXT:    li ra, 0
; ASM-NEXT:    jr t2
; ASM-NOT:     ld s1
;
; OBJ-LABEL: <jump>:
; OBJ-NOT:     ld s1
; OBJ:         ld t2, 0x10(a0)
; OBJ-NEXT:    ld s0, 0x8(a0)
; OBJ-NEXT:    ld sp, 0x0(a0)
; OBJ-NEXT:    li ra, 0x0
; OBJ-NEXT:    jr t2
; OBJ-NOT:     ld s1
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

; R_RISCV_PCREL_HI20 and R_RISCV_PCREL_LO12_I pair with the relaxation
; relocations. Without linker relaxation the pair is resolved in the object.
; RELOC: R_RISCV_PCREL_HI20 .L{{[^ ]*}} 0x0
; RELOC-NEXT: R_RISCV_RELAX - 0x0
; RELOC-NEXT: R_RISCV_PCREL_LO12_I .Lpcrel_hi{{[0-9]+}} 0x0
; RELOC-NEXT: R_RISCV_RELAX - 0x0
;
; NORELOC: Relocations [
; NORELOC-NOT: R_RISCV
