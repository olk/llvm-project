; RUN: not llc < %s -mtriple=aarch64-linux-gnu -mattr=+reserve-x18 -o /dev/null 2>&1 | FileCheck %s

; The shadow call stack pointer is a register of the thread.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) shadowcallstack {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump(ptr %to, ptr %value) shadowcallstack {
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

; CHECK: in function switch {{.*}}: switch between fibers with shadow call stack
; CHECK: in function jump {{.*}}: switch between fibers with shadow call stack
