; RUN: not llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -o /dev/null 2>&1 | FileCheck %s

; The matrix state belongs to the thread. The attributes of the state calling
; convention are not compatible with a switch between fibers.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @in_switch(ptr %from, ptr %to, ptr %value) "riscv_in" {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define ptr @out_switch(ptr %from, ptr %to, ptr %value) "riscv_out" {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define ptr @inout_switch(ptr %from, ptr %to, ptr %value) "riscv_inout" {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define ptr @preserves_switch(ptr %from, ptr %to, ptr %value) "riscv_preserves" {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @new_jump(ptr %to, ptr %value) "riscv_new" {
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

; CHECK: in function in_switch {{.*}}: switch between fibers in a function with matrix state
; CHECK: in function out_switch {{.*}}: switch between fibers in a function with matrix state
; CHECK: in function inout_switch {{.*}}: switch between fibers in a function with matrix state
; CHECK: in function preserves_switch {{.*}}: switch between fibers in a function with matrix state
; CHECK: in function new_jump {{.*}}: switch between fibers in a function with matrix state
