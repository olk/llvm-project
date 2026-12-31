; RUN: llc < %s -mtriple=aarch64-linux-gnu -O2 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=arm64-apple-macosx11.0.0 -O2 -verify-machineinstrs | FileCheck %s

; A function with a dynamic alloca addresses its local variables with x19.
; The switch saves x19 in word 3 of the state and the code at which the fiber
; continues reads it back.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @use(ptr, ptr)

define void @base_pointer(i32 %n, ptr %to) nounwind {
; CHECK-LABEL: base_pointer:
; CHECK:       mov x19, sp
; CHECK:       stp x17, x29, [x2]
; CHECK-NEXT:  stp x16, x19, [x2, #16]
; CHECK:       br x16
; CHECK-NEXT:  {{.?}}Lfiber_resume0:
; CHECK-NEXT:  ldr x19, [x0, #24]
; CHECK-NEXT:  ldr x1, [x19, #8]
; CHECK:       ret
entry:
  %vla = alloca i32, i32 %n, align 16
  %buf = alloca [128 x i8], align 64
  call void @use(ptr %buf, ptr %vla)
  %from = alloca [6 x ptr], align 8
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  call void @use(ptr %buf, ptr %vla)
  ret void
}
