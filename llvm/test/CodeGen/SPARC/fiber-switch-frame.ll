; RUN: llc < %s -mtriple=sparc64-linux-gnu -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,OPT
; RUN: llc < %s -mtriple=sparc64-linux-gnu -O0 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-linux-gnu -relocation-model=pic -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,OPT,PIC

; %sp, %fp and %i7 have the same values before and behind a switch.

@x = global i64 1

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare ptr @llvm.frameaddress.p0(i32)
declare ptr @llvm.returnaddress(i32)
declare void @use(ptr, ptr)
declare void @args(i64, i64, i64, i64, i64, i64, i64)

; There is no base pointer. The address of an over-aligned variable is a value
; like others, which a function with a dynamic allocation finds with %fp. The
; arguments on the stack are relative to %sp.
define void @dynamic(ptr %from, ptr %to, i64 %n) nounwind {
; CHECK-LABEL: dynamic:
; CHECK:       and %{{[a-z0-9]+}}, -64, [[ADDR:%[a-z0-9]+]]
; CHECK:       stx [[ADDR]], [%fp+[[SLOT:[0-9]+]]]
; CHECK:       call use
; CHECK:       .Lfiber_resume0:
; CHECK:       ldx [%fp+[[SLOT]]], [[A:%[a-z0-9]+]]
; CHECK:       ldx [[[A]]], [[V:%[a-z0-9]+]]
; CHECK-DAG:   add %sp, -64, %sp
; CHECK-DAG:   stx [[V]], [%sp+2223]
; CHECK:       ret
  %a = alloca i64, align 64
  %b = alloca i8, i64 %n
  call void @use(ptr %a, ptr %b)
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v = load volatile i64, ptr %a
  call void @args(i64 1, i64 2, i64 3, i64 4, i64 5, i64 6, i64 %v)
  ret void
}

define void @addresses(ptr %from, ptr %to, ptr %p, ptr %q) nounwind {
; CHECK-LABEL: addresses:
; CHECK:       .Lfiber_resume1:
; OPT-DAG:     add %fp, 2047, [[FRAME:%[a-z0-9]+]]
; OPT-DAG:     stx [[FRAME]], [%
; OPT-DAG:     stx %i7, [%
; CHECK:       ret
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %frame = call ptr @llvm.frameaddress.p0(i32 0)
  store ptr %frame, ptr %p
  %return = call ptr @llvm.returnaddress(i32 0)
  store ptr %return, ptr %q
  ret void
}

; The address of the global offset table is a value like others.
define i64 @global(ptr %from, ptr %to, ptr %p) nounwind {
; CHECK-LABEL: global:
; PIC:         sethi %hi(_GLOBAL_OFFSET_TABLE_
; CHECK:       .Lfiber_resume2:
; PIC-NOT:     _GLOBAL_OFFSET_TABLE_
; CHECK:       ret
  %v = load volatile i64, ptr @x
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %w = load volatile i64, ptr @x
  ret i64 %w
}
