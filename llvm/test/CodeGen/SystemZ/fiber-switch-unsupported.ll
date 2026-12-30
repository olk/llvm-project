; RUN: not llc < %s -mtriple=s390-linux-gnu-elf -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=s390x-ibm-zos -o /dev/null 2>&1 | FileCheck %s

; The 31-bit ELF and z/OS targets cannot switch between fibers. Without an
; explicit ELF environment the 31-bit triple has no object file format.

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
