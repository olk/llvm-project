; RUN: llc < %s -mtriple=aarch64-linux-gnu -aarch64-redzone | FileCheck %s

; __morestack changes the stack pointer and X10, so the function has to
; calculate the address again, although the check has done it already.

; CHECK-LABEL: redzone:
; CHECK:         sub x10, sp, #16
; CHECK:         cmp x10, x16
; CHECK-NEXT:    b.lo
; CHECK-NEXT:  .LBB0_1:
; CHECK-NEXT:    sub x10, sp, #16
; CHECK:         str x0, [x10]
define i64 @redzone(i64 %a) nounwind "split-stack" {
  %mem = alloca [2 x i64]
  call void asm sideeffect "str $1, [$0]", "{x10},r,~{memory}"(ptr %mem, i64 %a)
  %r = load i64, ptr %mem
  ret i64 %r
}
