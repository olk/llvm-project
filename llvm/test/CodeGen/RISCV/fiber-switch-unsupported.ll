; RUN: not llc < %s -mtriple=riscv32-linux-gnu -mattr=+m,+a,+f,+d,+c -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -target-abi lp64e -o /dev/null 2>&1 | FileCheck %s

; These targets and ABIs cannot switch between fibers.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) nounwind {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump(ptr %to, ptr %value) nounwind {
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

; CHECK: in function switch {{.*}}: switch between fibers on this target
; CHECK: in function jump {{.*}}: switch between fibers on this target
