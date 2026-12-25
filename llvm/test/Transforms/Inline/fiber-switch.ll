; RUN: opt -passes=inline -S < %s | FileCheck %s

; A function that switches to another fiber can be inlined.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define internal ptr @resume(ptr %to) {
  %state = alloca [6 x ptr]
  %result = call ptr @llvm.fiber.switch(ptr %state, ptr %to, ptr %state)
  ret ptr %result
}

; CHECK-NOT: @resume
; CHECK-LABEL: define ptr @caller(
; CHECK:         [[A:%.*]] = call ptr @llvm.fiber.switch(ptr [[S1:%.*]], ptr %to, ptr [[S1]])
; CHECK:         [[B:%.*]] = call ptr @llvm.fiber.switch(ptr [[S2:%.*]], ptr [[A]], ptr [[S2]])
; CHECK:         ret ptr [[B]]
; CHECK-NOT: @resume
define ptr @caller(ptr %to) {
  %a = call ptr @resume(ptr %to)
  %b = call ptr @resume(ptr %a)
  ret ptr %b
}
