; RUN: llc < %s -mtriple=sparc64-linux-gnu -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-linux-gnu -O0 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-linux-gnu -relocation-model=pic -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-linux-gnu -code-model=large -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-linux-gnu -mattr=+soft-float -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-linux-gnu -mcpu=ultrasparc3 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-linux-gnu -mcpu=niagara4 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-unknown-freebsd -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-unknown-netbsd -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-unknown-openbsd -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparcv9-sun-solaris2.11 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-linux-gnu -filetype=obj | llvm-objdump -d --no-show-raw-insn - | FileCheck %s --check-prefix=OBJ

; The state of the fiber to resume is in %o0, the value and the result are in
; %o1, and the state of this fiber is in %o2. flushw writes the register windows
; of the callers to the stack that is left.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

; The function needs a register window of its own, although it does not call a
; function.
define ptr @switch(ptr %from, ptr %to, ptr %value) nounwind {
; CHECK-LABEL: switch:
; CHECK:       save %sp, -128, %sp
; CHECK-DAG:   mov %i0, %o2
; CHECK-DAG:   mov %i1, %o0
; CHECK-DAG:   mov %i2, %o1
; CHECK:       .Lfiber_pc0:
; CHECK-NEXT:  rd %pc, %g1
; CHECK-NEXT:  add %g1, .Lfiber_resume0-.Lfiber_pc0, %g1
; CHECK-NEXT:  stx %sp, [%o2]
; CHECK-NEXT:  stx %fp, [%o2+8]
; CHECK-NEXT:  stx %g1, [%o2+16]
; CHECK-NEXT:  stx %i7, [%o2+24]
; CHECK-NEXT:  flushw
; CHECK-NEXT:  ldx [%o0+16], %g1
; CHECK-NEXT:  ldx [%o0+8], %fp
; CHECK-NEXT:  ldx [%o0+24], %i7
; CHECK-NEXT:  ldx [%o0], %sp
; CHECK-NEXT:  jmp %g1
; CHECK-NEXT:  mov -8, %o7
; CHECK-NEXT:  .Lfiber_resume0:
; CHECK:       restore
;
; OBJ-LABEL:   <switch>:
; OBJ:         [[#%x,PC:]]: rd %pc, %g1
; OBJ-NEXT:    [[#%x,PC+4]]: add %g1, 0x34, %g1
; OBJ:         [[#%x,PC+44]]: jmp %g1
; OBJ-NEXT:    [[#%x,PC+48]]: mov -0x8, %o7
; OBJ-NEXT:    [[#%x,PC+52]]: ret
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump(ptr %to, ptr %value) nounwind {
; CHECK-LABEL: jump:
; CHECK:       save %sp, -128, %sp
; CHECK-NOT:   fiber_pc
; CHECK-DAG:   mov %i0, %o0
; CHECK-DAG:   mov %i1, %o1
; CHECK-NOT:   stx
; CHECK:       flushw
; CHECK-NEXT:  ldx [%o0+16], %g1
; CHECK-NEXT:  ldx [%o0+8], %fp
; CHECK-NEXT:  ldx [%o0+24], %i7
; CHECK-NEXT:  ldx [%o0], %sp
; CHECK-NEXT:  jmp %g1
; CHECK-NEXT:  mov -8, %o7
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}
