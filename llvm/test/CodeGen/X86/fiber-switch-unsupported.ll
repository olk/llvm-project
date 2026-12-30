; RUN: not llc < %s -mtriple=x86_64-linux-gnux32 -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=x86_64-pc-windows-msvc -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=i686-pc-windows-msvc -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=i386-apple-macosx -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=x86_64-apple-ios-simulator -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=x86_64-apple-ios-macabi -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=x86_64_lfi-linux-gnu -o /dev/null 2>&1 | FileCheck %s

; CHECK: error: {{.*}}in function switch {{.*}}: switch between fibers on this target
; CHECK: error: {{.*}}in function jump {{.*}}: switch between fibers on this target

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
