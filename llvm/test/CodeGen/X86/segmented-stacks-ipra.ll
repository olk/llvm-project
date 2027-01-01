; RUN: llc < %s -mtriple=x86_64-linux-gnu -enable-ipra | FileCheck %s --check-prefix=X64
; RUN: llc < %s -mtriple=i386-linux-gnu -enable-ipra | FileCheck %s --check-prefix=X86

; With interprocedural register allocation, a caller may keep a value in a
; caller-saved register if the called function does not use this register.
; __morestack changes most of them, so the caller must not do that here.

define internal fastcc i32 @split(i32 inreg %x) noinline nounwind "split-stack" {
  %mem = alloca [100 x i32]
  store volatile i32 %x, ptr %mem
  %r = load volatile i32, ptr %mem
  ret i32 %r
}

define internal fastcc i32 @ordinary(i32 inreg %x) noinline nounwind {
  %mem = alloca [100 x i32]
  store volatile i32 %x, ptr %mem
  %r = load volatile i32, ptr %mem
  ret i32 %r
}

; X64-LABEL: call_split:
; X64:         movl %edi, %ebx
; X64:         callq split
; X64-NEXT:    addl %ebx, %eax
; X86-LABEL: call_split:
; X86:         movl {{[0-9]+}}(%esp), %esi
; X86:         calll split
; X86-NEXT:    addl %esi, %eax
define i32 @call_split(i32 %x) nounwind {
  %r = call fastcc i32 @split(i32 inreg %x)
  %s = add i32 %r, %x
  ret i32 %s
}

; X64-LABEL: call_ordinary:
; X64-NOT:     %ebx
; X64:         callq ordinary
; X64-NEXT:    addl
; X86-LABEL: call_ordinary:
; X86-NOT:     %esi
; X86:         calll ordinary
; X86-NEXT:    addl
define i32 @call_ordinary(i32 %x) nounwind {
  %r = call fastcc i32 @ordinary(i32 inreg %x)
  %s = add i32 %r, %x
  ret i32 %s
}

; A function that only known callers call does not have to keep callee-saved
; registers for them, but __morestack can call this one.

; X64-LABEL: split_norecurse:
; X64:         pushq %r14
; X64:         popq %r14
; X64:         callq __morestack
; X86-LABEL: split_norecurse:
; X86:         pushl %edi
; X86:         popl %edi
; X86:         calll __morestack
define internal i32 @split_norecurse(i32 %x) noinline nounwind norecurse "split-stack" {
  %mem = alloca [100 x i32]
  store volatile i32 %x, ptr %mem
  call void asm sideeffect "", "~{r14},~{edi}"()
  %r = load volatile i32, ptr %mem
  ret i32 %r
}

; X64-LABEL: ordinary_norecurse:
; X64-NOT:     pushq
; X64:         retq
; X86-LABEL: ordinary_norecurse:
; X86-NOT:     pushl
; X86:         retl
define internal i32 @ordinary_norecurse(i32 %x) noinline nounwind norecurse {
  %mem = alloca [100 x i32]
  store volatile i32 %x, ptr %mem
  call void asm sideeffect "", "~{r14},~{edi}"()
  %r = load volatile i32, ptr %mem
  ret i32 %r
}

define i32 @call_norecurse(i32 %x) nounwind {
  %r = call i32 @split_norecurse(i32 %x)
  %s = call i32 @ordinary_norecurse(i32 %r)
  ret i32 %s
}
