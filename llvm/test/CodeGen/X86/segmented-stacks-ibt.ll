; RUN: llc < %s -mtriple=x86_64-linux -verify-machineinstrs | FileCheck %s --check-prefix=X64
; RUN: llc < %s -mtriple=i686-linux -verify-machineinstrs | FileCheck %s --check-prefix=X86
; RUN: llc < %s -mtriple=x86_64-linux -filetype=obj | llvm-objdump -d - | FileCheck %s --check-prefix=OBJ64
; RUN: llc < %s -mtriple=i686-linux -filetype=obj | llvm-objdump -d - | FileCheck %s --check-prefix=OBJ32

declare void @use(ptr)
declare void @llvm.va_start.p0(ptr)

; __morestack enters the function behind the return with an indirect call.
define void @fixed() "split-stack" {
; X64-LABEL: fixed:
; X64:         endbr64
; X64-NEXT:    leaq
; X64:         callq __morestack
; X64-NEXT:    retq
; X64-NEXT:    endbr64
;
; X86-LABEL: fixed:
; X86:         endbr32
; X86-NEXT:    leal
; X86:         calll __morestack
; X86-NEXT:    .cfi_def_cfa_offset 4
; X86-NEXT:    retl
; X86-NEXT:    endbr32
  %mem = alloca [300 x i8]
  call void @use(ptr %mem)
  ret void
}

define void @nested(ptr nest %closure) "split-stack" {
; X64-LABEL: nested:
; X64:         endbr64
; X64-NEXT:    leaq
; X64:         callq __morestack
; X64-NEXT:    retq
; X64-NEXT:    endbr64
; X64-NEXT:    movq %rax, %r10
  %mem = alloca [300 x i8]
  call void @use(ptr %mem)
  call void @use(ptr %closure)
  ret void
}

; __morestack_non_split and lld recognize a variadic function by the bytes behind
; the return. They expect the endbr there.
define void @variadic(i32 %count, ...) "split-stack" {
; X64-LABEL: variadic:
; X64:         endbr64
; X64-NEXT:    cmpq %fs:112, %rsp
; X64:         callq __morestack
; X64-NEXT:    retq
; X64-NEXT:    endbr64
; X64-NEXT:    leaq 24(%rbp), %r11
; X64-NEXT:    movq %r11, %r10
; X64-NEXT:    jmp
;
; X86-LABEL: variadic:
; X86:         endbr32
; X86-NEXT:    cmpl %gs:48, %esp
; X86:         calll __morestack
; X86-NEXT:    .cfi_def_cfa_offset 4
; X86-NEXT:    retl
; X86-NEXT:    endbr32
; X86-NEXT:    leal 20(%ebp), %ecx
; X86-NEXT:    jmp
;
; OBJ64-LABEL: <variadic>:
; OBJ64:         c3 retq
; OBJ64:         c3 retq
; OBJ64-NEXT:    f3 0f 1e fa endbr64
; OBJ64-NEXT:    4c 8d 5d 18 leaq 0x18(%rbp), %r11
; OBJ64-NEXT:    4d 89 da movq %r11, %r10
;
; OBJ32-LABEL: <variadic>:
; OBJ32:         c3 retl
; OBJ32:         c3 retl
; OBJ32-NEXT:    f3 0f 1e fb endbr32
; OBJ32-NEXT:    8d 4d 14 leal 0x14(%ebp), %ecx
  %args = alloca [24 x i8], align 16
  call void @llvm.va_start.p0(ptr %args)
  call void @use(ptr %args)
  ret void
}

; On i386, the function pops the address of its result.
define void @variadic_sret(ptr sret([5 x i32]) %result, ...) "split-stack" {
; X86-LABEL: variadic_sret:
; X86:         calll __morestack
; X86-NEXT:    .cfi_def_cfa_offset 4
; X86-NEXT:    retl $4
; X86-NEXT:    endbr32
; X86-NEXT:    leal 20(%ebp), %ecx
;
; OBJ32-LABEL: <variadic_sret>:
; OBJ32:         c2 04 00 retl $0x4
; OBJ32:         c2 04 00 retl $0x4
; OBJ32-NEXT:    f3 0f 1e fb endbr32
; OBJ32-NEXT:    8d 4d 14 leal 0x14(%ebp), %ecx
  %args = alloca [24 x i8], align 16
  call void @llvm.va_start.p0(ptr %args)
  call void @use(ptr %args)
  ret void
}

!llvm.module.flags = !{!0}
!0 = !{i32 8, !"cf-protection-branch", i32 1}
