; RUN: not llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c -o /dev/null 2>&1 | FileCheck %s --check-prefix=SW
; RUN: not llc < %s -mtriple=riscv64-linux-gnu -mattr=+m,+a,+f,+d,+c,+zimop -o /dev/null 2>&1 | FileCheck %s --check-prefix=HW

; The shadow stack pointer belongs to the thread. The software shadow call
; stack and the hardware shadow stack of Zicfiss are not switched.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @scs_switch(ptr %from, ptr %to, ptr %value) shadowcallstack {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @scs_jump(ptr %to, ptr %value) shadowcallstack {
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

define ptr @hw_switch(ptr %from, ptr %to, ptr %value) "hw-shadow-stack" {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @hw_jump(ptr %to, ptr %value) "hw-shadow-stack" {
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

; SW: in function scs_switch {{.*}}: switch between fibers with shadow stack
; SW: in function scs_jump {{.*}}: switch between fibers with shadow stack
; SW-NOT: hw_switch
; SW-NOT: hw_jump
;
; HW: in function scs_switch {{.*}}: switch between fibers with shadow stack
; HW: in function scs_jump {{.*}}: switch between fibers with shadow stack
; HW: in function hw_switch {{.*}}: switch between fibers with shadow stack
; HW: in function hw_jump {{.*}}: switch between fibers with shadow stack
