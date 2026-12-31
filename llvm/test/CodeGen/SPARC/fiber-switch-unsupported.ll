; RUN: not llc < %s -mtriple=sparc-linux-gnu -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=sparc-linux-gnu -mcpu=v9 -mattr=+v8plus -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=sparcel-elf -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=sparcv9-unknown-unknown-macho -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=sparc64-linux-gnu -mattr=+reserve-g1 -o /dev/null 2>&1 | FileCheck %s --check-prefix=RESERVED
; RUN: not llc < %s -mtriple=sparc64-linux-gnu -mattr=+reserve-o0 -o /dev/null 2>&1 | FileCheck %s --check-prefix=RESERVED
; RUN: not llc < %s -mtriple=sparc64-linux-gnu -mattr=+reserve-o1 -o /dev/null 2>&1 | FileCheck %s --check-prefix=RESERVED
; RUN: not llc < %s -mtriple=sparc64-linux-gnu -mattr=+reserve-o2 -o /dev/null 2>&1 | FileCheck %s --check-prefix=RESERVED
; RUN: llc < %s -mtriple=sparc64-linux-gnu -mattr=+reserve-g2,+reserve-l0,+reserve-o3 -o /dev/null

; Fibers need the 64-bit ABI and ELF.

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
; RESERVED: in function switch {{.*}}: switch between fibers with a reserved register
; RESERVED: in function jump {{.*}}: switch between fibers with a reserved register
