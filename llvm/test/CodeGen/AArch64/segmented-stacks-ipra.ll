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

; A function that only known callers call does not have to keep callee-saved
; registers for them, but __morestack can call this one.

; CHECK-LABEL: split_norecurse:
; CHECK:         b.lo
; CHECK:         stp x29, x28, [sp
; CHECK:         ldp x29, x28, [sp
define internal i64 @split_norecurse(i64 %x) noinline nounwind norecurse "split-stack" {
  %mem = alloca [10 x i64]
  store volatile i64 %x, ptr %mem
  call void asm sideeffect "", "~{x28},~{x29}"()
  %r = load volatile i64, ptr %mem
  ret i64 %r
}

; CHECK-LABEL: ordinary_norecurse:
; CHECK-NOT:     x28
; CHECK:         ret
define internal i64 @ordinary_norecurse(i64 %x) noinline nounwind norecurse {
  %mem = alloca [10 x i64]
  store volatile i64 %x, ptr %mem
  call void asm sideeffect "", "~{x28},~{x29}"()
  %r = load volatile i64, ptr %mem
  ret i64 %r
}

define i64 @call_norecurse(i64 %x) nounwind {
  %r = call i64 @split_norecurse(i64 %x)
  %s = call i64 @ordinary_norecurse(i64 %r)
  ret i64 %s
}
