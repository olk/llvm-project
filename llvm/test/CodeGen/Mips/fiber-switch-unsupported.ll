; RUN: not llc < %s -mtriple=mips64el-linux-gnuabin32 -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=mips64-linux-gnu -target-abi=n32 -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=mipsel-linux-gnu -mattr=+mips16 -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=mipsel-linux-gnu -mcpu=mips32r2 -mattr=+micromips -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=mipsel-linux-gnu -mcpu=mips32r6 -mattr=+micromips -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=nanomips-elf -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=mipsel-windows-gnu -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc < %s -mtriple=mipsel-linux-gnu -mattr=+reserve-gpr4 -o /dev/null 2>&1 | FileCheck %s --check-prefix=RESERVED
; RUN: not llc < %s -mtriple=mipsel-linux-gnu -mattr=+reserve-gpr12 -o /dev/null 2>&1 | FileCheck %s --check-prefix=RESERVED
; RUN: not llc < %s -mtriple=mips64-linux-gnuabi64 -mattr=+reserve-gpr23 -o /dev/null 2>&1 | FileCheck %s --check-prefix=RESERVED
; RUN: not llc < %s -mtriple=mips64-linux-gnuabi64 -mattr=+reserve-gpr28 -o /dev/null 2>&1 | FileCheck %s --check-prefix=RESERVED
; RUN: llc < %s -mtriple=mipsel-linux-gnu -mattr=+reserve-gpr16 -o /dev/null

; Only ELF targets with the O32 or N64 ABI can switch between fibers, and only
; code with the standard encoding of instructions.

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
