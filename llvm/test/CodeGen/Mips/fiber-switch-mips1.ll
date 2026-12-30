; RUN: llc < %s -mtriple=mips-linux-gnu -mcpu=mips1 -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,MIPS1
; RUN: llc < %s -mtriple=mipsel-linux-gnu -mcpu=mips1 -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,MIPS1
; RUN: llc < %s -mtriple=mips-linux-gnu -mcpu=mips2 -verify-machineinstrs | FileCheck %s --check-prefix=CHECK

; On MIPS I, an instruction cannot use a register that the previous instruction
; loads.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)
declare void @use(ptr, ptr)

; The jump reads $4 with its first load.
define void @load_before_jump(ptr %p) nounwind {
; CHECK-LABEL: load_before_jump:
; CHECK:       lw $4, 0($4)
; MIPS1-NEXT:  nop
; CHECK-NEXT:  lw $25, 8($4)
  %to = load ptr, ptr %p
  call void @llvm.fiber.jump(ptr %to, ptr poison)
  unreachable
}

; The base pointer is used right behind the switch.
define i32 @use_after_switch(ptr %from, ptr %to, i32 %n) nounwind {
; CHECK-LABEL: use_after_switch:
; CHECK:       $fiber_resume0:
; CHECK-NEXT:  lw $23, 16($4)
; MIPS1-NEXT:  nop
; CHECK-NEXT:  lw ${{[0-9]+}}, {{[0-9]+}}($23)
  %a = alloca i32, align 64
  %b = alloca i8, i32 %n
  call void @use(ptr %a, ptr %b)
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v = load volatile i32, ptr %a
  ret i32 %v
}
