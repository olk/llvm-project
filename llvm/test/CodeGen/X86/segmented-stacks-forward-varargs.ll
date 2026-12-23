; RUN: llc < %s -mcpu=generic -mtriple=x86_64-linux -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mcpu=generic -mtriple=i686-linux -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -O0 -mcpu=generic -mtriple=x86_64-linux -verify-machineinstrs | FileCheck %s

; A function that forwards its variadic arguments cannot continue on another
; stack segment, because the size of the arguments is unknown. It has no check,
; and the .note.GNU-no-split-stack section tells the linker about it.

; CHECK-LABEL: forward:
; CHECK-NOT: __morestack
; CHECK: jmp callee
; CHECK: .section ".note.GNU-split-stack","",@progbits
; CHECK-NEXT: .section ".note.GNU-no-split-stack","",@progbits

declare void @callee(ptr, ...)

define void @forward(ptr %this, ...) "split-stack" "thunk" {
  %adjusted = getelementptr i8, ptr %this, i32 8
  musttail call void (ptr, ...) @callee(ptr %adjusted, ...)
  ret void
}
