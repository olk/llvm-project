; RUN: not llc < %s -mtriple=arm64e-apple-macosx -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=arm64-apple-ios -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=arm64-apple-ios-simulator -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=arm64-apple-ios-macabi -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=arm64_32-apple-watchos -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=arm64-apple-macosx -mattr=-fp-armv8 -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=aarch64-pc-windows-msvc -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=aarch64-linux-gnu_ilp32 -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=aarch64_lfi-linux-gnu -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=aarch64-linux-pauthtest -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=aarch64-linux-gnu -mattr=-fp-armv8 -o /dev/null 2>&1 | FileCheck %s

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
