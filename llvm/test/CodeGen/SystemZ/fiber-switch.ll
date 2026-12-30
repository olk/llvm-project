; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z10 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z10 -O0 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z13 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z13 -O0 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z14 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z14 -O0 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z17 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z17 -O0 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z13 -relocation-model=pic -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z13 -mattr=+backchain -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z13 -mattr=+packed-stack -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z13 -mattr=+soft-float -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z13 -relocation-model=pic -mattr=+backchain,+packed-stack,+soft-float -verify-machineinstrs | FileCheck %s

; A switch is not a call and does not change the floating-point environment.
; The state of the fiber to resume is in r2, the value and the result are in
; r3, and the state of this fiber is in r4. The code at the point at which a
; fiber continues reads the values of its own fiber from the state.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @switch(ptr %from, ptr %to, ptr %value) nounwind {
; CHECK-LABEL: switch:
; CHECK:       larl %r1, .Lfiber_resume0
; CHECK-NEXT:  stg %r15, 0(%r4)
; CHECK-NEXT:  stg %r11, 8(%r4)
; CHECK-NEXT:  stg %r1, 16(%r4)
; CHECK-NEXT:  stg %r12, 24(%r4)
; CHECK-NEXT:  stg %r13, 32(%r4)
; CHECK-NEXT:  lg %r5, 16(%r2)
; CHECK-NEXT:  lg %r11, 8(%r2)
; CHECK-NEXT:  lg %r12, 24(%r2)
; CHECK-NEXT:  lg %r13, 32(%r2)
; CHECK-NEXT:  lghi %r14, 0
; CHECK-NEXT:  lg %r15, 0(%r2)
; CHECK-NEXT:  br %r5
; CHECK-NEXT:  .Lfiber_resume0:
; CHECK:       lgr %r2, %r3
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @jump(ptr %to, ptr %value) nounwind {
; CHECK-LABEL: jump:
; CHECK-NOT:   .Lfiber_resume
; CHECK:       lg %r5, 16(%r2)
; CHECK-NEXT:  lg %r11, 8(%r2)
; CHECK-NEXT:  lg %r12, 24(%r2)
; CHECK-NEXT:  lg %r13, 32(%r2)
; CHECK-NEXT:  lghi %r14, 0
; CHECK-NEXT:  lg %r15, 0(%r2)
; CHECK-NEXT:  br %r5
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}
