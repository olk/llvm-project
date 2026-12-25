; RUN: llc < %s -mtriple=x86_64-linux-gnu -verify-machineinstrs | FileCheck %s

; -mindirect-branch-cs-prefix also applies to the jump of a switch.

; CHECK-LABEL: switch:
; CHECK:         cs
; CHECK-NEXT:    jmp __x86_indirect_thunk_r11
; CHECK-LABEL: jump:
; CHECK:         cs
; CHECK-NEXT:    jmp __x86_indirect_thunk_r11

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) nounwind #0 {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump(ptr %to, ptr %value) nounwind #0 {
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

attributes #0 = { "target-features"="+retpoline-indirect-calls,+retpoline-indirect-branches,+retpoline-external-thunk" }

!llvm.module.flags = !{!0}
!0 = !{i32 4, !"indirect_branch_cs_prefix", i32 1}
