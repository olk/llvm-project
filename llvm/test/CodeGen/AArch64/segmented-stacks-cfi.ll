; RUN: llc < %s -mtriple=aarch64-linux-gnu -verify-machineinstrs | FileCheck %s

; Neither the check nor the call of __morestack change the stack pointer. If the
; block before them in memory has a frame, the unwind information for the call
; starts with the state at the entry of the function.

declare void @dummy_use(ptr)
declare void @no_return() noreturn

define void @after_epilogue() "split-stack" uwtable(async) {
; CHECK-LABEL: after_epilogue:
; CHECK:         cmp x10, x16
; CHECK-NEXT:    b.lo [[SLOW:.LBB[0-9_]+]]
; CHECK:         ret
; CHECK-NEXT:  [[SLOW]]:
; CHECK-NEXT:    mov w11, #0
; CHECK-NEXT:    adr x12, [[RESUME:.Lmorestack_resume[0-9]+]]
; CHECK-NEXT:    b __morestack
; CHECK-NEXT:  [[RESUME]]:
  %mem = alloca [10 x i32]
  call void @dummy_use(ptr %mem)
  ret void
}

define void @after_noreturn(i1 %c) "split-stack" uwtable(async) {
; CHECK-LABEL: after_noreturn:
; CHECK:         cmp x10, x16
; CHECK-NEXT:    b.lo [[SLOW:.LBB[0-9_]+]]
; CHECK:         bl no_return
; CHECK-NEXT:  [[SLOW]]:
; CHECK-NEXT:    .cfi_def_cfa wsp, 0
; CHECK-NEXT:    .cfi_same_value w30
; CHECK:         mov w11, #0
; CHECK-NEXT:    adr x12, [[RESUME:.Lmorestack_resume[0-9]+]]
; CHECK-NEXT:    b __morestack
; CHECK-NEXT:  [[RESUME]]:
  %mem = alloca [10 x i32]
  br i1 %c, label %stop, label %exit, !prof !0

stop:
  call void @no_return()
  unreachable

exit:
  call void @dummy_use(ptr %mem)
  ret void
}

!0 = !{!"branch_weights", i32 1, i32 2000}
