; RUN: llc < %s -mtriple=aarch64-linux-gnu -enable-ipra | FileCheck %s

; With interprocedural register allocation, a caller may keep a value in a
; caller-saved register if the called function does not use this register.
; __morestack changes most of them, so the caller must not do that here.

define internal i64 @split(i64 %x) noinline nounwind "split-stack" {
  %mem = alloca [100 x i64]
  store volatile i64 %x, ptr %mem
  %r = load volatile i64, ptr %mem
  ret i64 %r
}

define internal i64 @ordinary(i64 %x) noinline nounwind {
  %mem = alloca [100 x i64]
  store volatile i64 %x, ptr %mem
  %r = load volatile i64, ptr %mem
  ret i64 %r
}

; CHECK-LABEL: call_split:
; CHECK:         mov [[SAVED:x(19|2[0-8])]], x0
; CHECK:         bl split
; CHECK-NEXT:    add x0, x0, [[SAVED]]
define i64 @call_split(i64 %x) nounwind {
  %r = call i64 @split(i64 %x)
  %s = add i64 %r, %x
  ret i64 %s
}

; CHECK-LABEL: call_ordinary:
; CHECK:         mov [[REG:x([1-9]|1[0-7])]], x0
; CHECK:         bl ordinary
; CHECK-NEXT:    add x0, x0, [[REG]]
define i64 @call_ordinary(i64 %x) nounwind {
  %r = call i64 @ordinary(i64 %x)
  %s = add i64 %r, %x
  ret i64 %s
}
