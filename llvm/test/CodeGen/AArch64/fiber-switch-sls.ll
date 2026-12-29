; RUN: llc < %s -mtriple=aarch64-linux-gnu -mattr=+harden-sls-retbr -verify-machineinstrs | FileCheck %s --check-prefix=DSB
; RUN: llc < %s -mtriple=aarch64-linux-gnu -mattr=+harden-sls-retbr,+sb -verify-machineinstrs | FileCheck %s --check-prefix=SB
; RUN: llc < %s -mtriple=aarch64-linux-gnu -verify-machineinstrs | FileCheck %s --check-prefix=NONE

; Straight-line speculation hardening adds a barrier after the indirect branch
; of a switch, also inside the pseudo. The resume label is after the barrier.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) nounwind {
; DSB-LABEL: switch:
; DSB:       br x16
; DSB-NEXT:  dsb sy
; DSB-NEXT:  isb
; DSB-NEXT:  .Lfiber_resume0:
; SB-LABEL: switch:
; SB:        br x16
; SB-NEXT:   sb
; SB-NEXT:   .Lfiber_resume0:
; NONE-LABEL: switch:
; NONE:      br x16
; NONE-NEXT: .Lfiber_resume0:
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump(ptr %to, ptr %value) nounwind {
; DSB-LABEL: jump:
; DSB:       br x16
; DSB-NEXT:  dsb sy
; DSB-NEXT:  isb
; DSB-NEXT:  .Lfunc_end
; SB-LABEL: jump:
; SB:        br x16
; SB-NEXT:   sb
; SB-NEXT:   .Lfunc_end
; NONE-LABEL: jump:
; NONE:      br x16
; NONE-NEXT: .Lfunc_end
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}
