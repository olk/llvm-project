; RUN: not llc < %s -mtriple=aarch64-linux-gnu -o /dev/null 2>&1 | FileCheck %s

; Speculative load hardening keeps its state in x16 and in the stack pointer.
; Another fiber has neither.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) speculative_load_hardening {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump(ptr %to, ptr %value) speculative_load_hardening {
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

; CHECK: in function switch {{.*}}: switch between fibers with speculative load hardening
; CHECK: in function jump {{.*}}: switch between fibers with speculative load hardening
