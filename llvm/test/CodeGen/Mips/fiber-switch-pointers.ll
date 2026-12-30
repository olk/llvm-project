; RUN: llc < %s -mtriple=mipsel-linux-gnu -verify-machineinstrs | FileCheck %s --check-prefix=CHECK
; RUN: llc < %s -mtriple=mips-linux-gnu -mcpu=mips32r6 -verify-machineinstrs | FileCheck %s --check-prefix=CHECK
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 -verify-machineinstrs | FileCheck %s --check-prefix=CHECK
; RUN: llc < %s -mtriple=mips64-linux-gnuabi64 -O0 -verify-machineinstrs | FileCheck %s --check-prefix=CHECK
; RUN: llc < %s -mtriple=mipsel-linux-gnu -relocation-model=pic -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,PIC
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 -relocation-model=pic -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,PIC
; RUN: llc < %s -mtriple=mipsel-elf -mattr=+noabicalls -mgpopt -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,SDATA
; RUN: llc < %s -mtriple=mips64-elf -target-abi=n64 -mattr=+noabicalls -mgpopt -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,SDATA

; $23, $28 and $30 have the same values before and behind a switch.

@x = global i32 1

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @use(ptr, ptr)
declare void @f(i32)

; $30 is the frame pointer and $23 the base pointer. The register allocator does
; not know them, so that nothing but the switch can save them.
define i32 @frame_and_base(ptr %from, ptr %to, i32 %n) nounwind {
; CHECK-LABEL: frame_and_base:
; CHECK:       move $fp, $sp
; CHECK:       move $23, $sp
; CHECK:       fiber_resume0:
; CHECK-NEXT:  l{{[dw]}} $23, {{16|32}}($4)
; CHECK-NOT:   $23
; CHECK:       lw ${{[0-9]+}}, {{[0-9]+}}($23)
; CHECK:       move $sp, $fp
  %a = alloca i32, align 64
  %b = alloca i8, i32 %n
  call void @use(ptr %a, ptr %b)
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v = load volatile i32, ptr %a
  ret i32 %v
}

; PIC code gets addresses from the GOT, and code without abicalls finds small
; data with $gp. The function that is called has to find the GOT with $gp, too.
define void @global_pointer(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: global_pointer:
; CHECK:       fiber_resume1:
; CHECK-NEXT:  l{{[dw]}} $23, {{16|32}}($4)
; PIC:         l{{[dw]}} [[X:\$[0-9]+]], %got{{(_disp)?}}(x)([[GP:\$(23|gp|fp)]])
; PIC:         l{{[dw]}} $25, %call16(f)([[GP]])
; PIC:         jalr{{c?}} $25
; SDATA-NOT:   $gp
; SDATA:       lw $4, %gp_rel(x)($gp)
  call void @f(i32 0)
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v = load volatile i32, ptr @x
  call void @f(i32 %v)
  ret void
}
