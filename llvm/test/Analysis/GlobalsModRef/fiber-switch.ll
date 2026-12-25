; RUN: opt -aa-pipeline=basic-aa,globals-aa -passes='require<globals-aa>,gvn' -S < %s | FileCheck %s

; While a fiber is suspended, other fibers can call the functions of the module.
; They can change an internal global variable whose address is never taken, and
; read what this fiber stored.

@internal = internal global i32 0

define i32 @reload(ptr %from, ptr %to) {
; CHECK-LABEL: @reload(
; CHECK:         store i32 1, ptr @internal
; CHECK-NEXT:    call ptr @llvm.fiber.switch
; CHECK-NEXT:    %n = load i32, ptr @internal
; CHECK-NEXT:    ret i32 %n
  store i32 1, ptr @internal
  %unused = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %n = load i32, ptr @internal
  ret i32 %n
}

define void @increment() {
  %n = load i32, ptr @internal
  %n1 = add i32 %n, 1
  store i32 %n1, ptr @internal
  ret void
}

; No attribute but nounwind can be given to the switch.
; CHECK: declare ptr @llvm.fiber.switch(ptr, ptr, ptr) [[ATTRS:#[0-9]+]]
; CHECK: attributes [[ATTRS]] = { nounwind }
declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
