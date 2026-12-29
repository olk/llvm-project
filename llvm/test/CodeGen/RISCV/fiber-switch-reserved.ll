; RUN: not llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+reserve-x1 -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+reserve-x5 -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+reserve-x7 -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+reserve-x8 -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+reserve-x9 -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+reserve-x12 -o /dev/null 2>&1 | FileCheck %s

; The sequence uses ra, sp, t0, t2, s0, s1, a0, a1 and a2. A switch cannot be
; emitted if one of them is reserved by a command line option.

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

; CHECK: in function switch {{.*}}: switch between fibers with a reserved register
; CHECK: in function jump {{.*}}: switch between fibers with a reserved register
