; RUN: split-file %s %t
; RUN: llc < %t/fixed.ll -mtriple=x86_64-linux -verify-machineinstrs | FileCheck %s --check-prefix=X64
; RUN: llc < %t/fixed.ll -mtriple=i686-linux -verify-machineinstrs | FileCheck %s --check-prefix=X86
; RUN: not llc < %t/variadic.ll -mtriple=x86_64-linux -filetype=null 2>&1 | FileCheck %s --check-prefix=ERR
; RUN: not llc < %t/variadic.ll -mtriple=i686-linux -filetype=null 2>&1 | FileCheck %s --check-prefix=ERR

; __morestack enters the function behind the return with an indirect call.

; X64-LABEL: fixed:
; X64:         endbr64
; X64-NEXT:    leaq
; X64:         callq __morestack
; X64-NEXT:    retq
; X64-NEXT:    endbr64

; X86-LABEL: fixed:
; X86:         endbr32
; X86-NEXT:    leal
; X86:         calll __morestack
; X86-NEXT:    retl
; X86-NEXT:    endbr32

; X64-LABEL: nested:
; X64:         endbr64
; X64-NEXT:    leaq
; X64:         callq __morestack
; X64-NEXT:    retq
; X64-NEXT:    endbr64
; X64-NEXT:    movq %rax, %r10

; __morestack_non_split expects another instruction there in variadic functions.
; ERR: error: {{.*}} in function variadic void (i32, ...): segmented stacks do not support variadic functions with indirect branch tracking

;--- fixed.ll
declare void @use(ptr)

define void @fixed() "split-stack" {
  %mem = alloca [300 x i8]
  call void @use(ptr %mem)
  ret void
}

define void @nested(ptr nest %closure) "split-stack" {
  %mem = alloca [300 x i8]
  call void @use(ptr %mem)
  call void @use(ptr %closure)
  ret void
}

!llvm.module.flags = !{!0}
!0 = !{i32 8, !"cf-protection-branch", i32 1}

;--- variadic.ll
declare void @llvm.va_start.p0(ptr)

define void @variadic(i32 %count, ...) "split-stack" {
  %args = alloca [24 x i8], align 16
  call void @llvm.va_start.p0(ptr %args)
  ret void
}

!llvm.module.flags = !{!0}
!0 = !{i32 8, !"cf-protection-branch", i32 1}
