; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -O0 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -mcpu=pwr9 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -mcpu=pwr10 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -mcpu=pwr10 -O0 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -relocation-model=pic -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -target-abi=elfv1 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -O0 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -mcpu=pwr8 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -mcpu=pwr10 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -relocation-model=pic -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -target-abi=elfv2 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -target-abi=elfv2 -mcpu=pwr10 -O0 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-musl -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-unknown-freebsd -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -filetype=obj | llvm-objdump -d --no-show-raw-insn - | FileCheck %s --check-prefix=OBJ
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -target-abi=elfv2 -filetype=obj | llvm-objdump -d --no-show-raw-insn - | FileCheck %s --check-prefix=OBJ

; The state of the fiber to resume is in r3, the value and the result are in r4,
; and the state of this fiber is in r5. The code that resumes a fiber loads r1,
; r2 and r31 for it, and jumps to the address in r12, because a function expects
; its address there. The fiber itself loads r30 from its state, whose address
; is in r3 then.

; The function saves lr for its caller, although it does not call a function. It
; needs no code for the TOC pointer.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) nounwind {
; CHECK-LABEL: switch:
; CHECK-NOT:   .Lfunc_gep
; CHECK-DAG:   mflr r0
; CHECK-DAG:   std{{u|ux}} r1,
; CHECK-DAG:   std r0, {{[0-9]+}}(r1)
; CHECK:       bcl 20, 31, .Lfiber_pc0
; CHECK-NEXT:  .Lfiber_pc0:
; CHECK-NEXT:  mflr r6
; CHECK-NEXT:  addi r6, r6, .Lfiber_resume0-.Lfiber_pc0
; CHECK-NEXT:  std r1, 0(r5)
; CHECK-NEXT:  std r31, 8(r5)
; CHECK-NEXT:  std r6, 16(r5)
; CHECK-NEXT:  std r2, 24(r5)
; CHECK-NEXT:  std r30, 32(r5)
; CHECK-NEXT:  ld r12, 16(r3)
; CHECK-NEXT:  ld r31, 8(r3)
; CHECK-NEXT:  ld r2, 24(r3)
; CHECK-NEXT:  li r0, 0
; CHECK-NEXT:  mtlr r0
; CHECK-NEXT:  mtctr r12
; CHECK-NEXT:  ld r1, 0(r3)
; CHECK-NEXT:  bctr
; CHECK-NEXT:  .Lfiber_resume0:
; CHECK-NEXT:  ld r30, 32(r3)
; CHECK:       mr r3, r4
; CHECK:       ld r0, 16(r1)
; CHECK:       mtlr r0
; CHECK:       blr
;
; OBJ-LABEL:   <switch>:
; OBJ:         bcl 20, 31, 0x[[#%x,PC:]]
; OBJ-NEXT:    [[#%x,PC]]: mflr 6
; OBJ-NEXT:    addi 6, 6, 60
; OBJ:         [[#%x,PC+56]]: bctr
; OBJ-NEXT:    [[#%x,PC+60]]: ld 30, 32(3)
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

; Nothing is saved for a caller but lr.
define void @jump(ptr %to, ptr %value) nounwind {
; CHECK-LABEL: jump:
; CHECK-NOT:   .Lfunc_gep
; CHECK-NOT:   std r{{[1-9]}}
; CHECK-NOT:   .Lfiber_pc
; CHECK:       ld r12, 16(r3)
; CHECK-NEXT:  ld r31, 8(r3)
; CHECK-NEXT:  ld r2, 24(r3)
; CHECK-NEXT:  li r0, 0
; CHECK-NEXT:  mtlr r0
; CHECK-NEXT:  mtctr r12
; CHECK-NEXT:  ld r1, 0(r3)
; CHECK-NEXT:  bctr
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}
