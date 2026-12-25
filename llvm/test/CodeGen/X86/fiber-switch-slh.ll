; RUN: not llc < %s -mtriple=x86_64-linux-gnu -o /dev/null 2>&1 | FileCheck %s --implicit-check-not=error:

; Speculative load hardening expects that a call returns with the predicate state
; in the stack pointer, and it compares the return address on the stack. Another
; fiber does neither.

; CHECK: error: {{.*}}in function switch {{.*}}: switch between fibers with speculative load hardening
; CHECK: error: {{.*}}in function jump {{.*}}: switch between fibers with speculative load hardening

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) speculative_load_hardening {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  %n = load ptr, ptr %result
  ret ptr %n
}

define void @jump(ptr %to, ptr %value) speculative_load_hardening {
  %n = load ptr, ptr %value
  call void @llvm.fiber.jump(ptr %to, ptr %n)
  unreachable
}

define ptr @not_hardened(ptr %from, ptr %to, ptr %value) {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}
