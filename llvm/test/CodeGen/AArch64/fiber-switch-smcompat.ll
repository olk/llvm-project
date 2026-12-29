; RUN: llc < %s -mtriple=aarch64-linux-gnu -mattr=+sme -verify-machineinstrs | FileCheck %s

; A streaming-compatible function does not run in streaming mode. A switch
; needs no change of the streaming mode.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define ptr @compatible(ptr %from, ptr %to, ptr %value) nounwind "aarch64_pstate_sm_compatible" {
; CHECK-LABEL: compatible:
; CHECK-NOT:   smstart
; CHECK-NOT:   smstop
; CHECK:       adr x16, .Lfiber_resume0
; CHECK:       br x16
; CHECK-NEXT:  .Lfiber_resume0:
; CHECK-NEXT:  ldr x19, [x0, #24]
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}
