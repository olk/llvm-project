; RUN: rm -rf %t && split-file %s %t
; RUN: not llc < %t/varargs.ll -mtriple=x86_64-linux -filetype=null 2>&1 | FileCheck %t/varargs.ll
; RUN: not llc < %t/varargs.ll -mtriple=i686-linux -filetype=null 2>&1 | FileCheck %t/varargs.ll
; RUN: not llc < %t/thunks.ll -mtriple=x86_64-linux -code-model=large -filetype=null 2>&1 | FileCheck %t/thunks.ll
; RUN: not llc < %t/register-args.ll -mtriple=i686-linux -filetype=null 2>&1 | FileCheck %t/register-args.ll

; Functions that the split-stack prologue does not support are errors.

;--- varargs.ll
; CHECK: error: {{.*}}in function varargs {{.*}}: segmented stacks do not support variadic functions
; CHECK-NOT: error:

declare void @dummy_use(ptr)

define void @varargs(i32 %count, ...) "split-stack" {
  %mem = alloca i32
  call void @dummy_use(ptr %mem)
  ret void
}

; This function needs no check.
define void @no_frame(i32 %count, ...) "split-stack" {
  ret void
}

;--- thunks.ll
; CHECK: error: {{.*}}in function thunks {{.*}}: segmented stacks do not support the large code model with thunks for indirect calls
; CHECK-NOT: error:

declare void @dummy_use(ptr)

define void @thunks() "split-stack" "target-features"="+retpoline-indirect-calls" {
  %mem = alloca i32
  call void @dummy_use(ptr %mem)
  ret void
}

;--- register-args.ll
; CHECK: error: {{.*}}in function register_args {{.*}}: segmented stacks need a register that does not hold an argument
; CHECK-NOT: error:

declare void @dummy_use(ptr, i32)

define void @register_args(i32 inreg %a, i32 inreg %b, i32 inreg %c) "split-stack" {
  %mem = alloca [1000 x i8]
  call void @dummy_use(ptr %mem, i32 %a)
  call void @dummy_use(ptr %mem, i32 %b)
  call void @dummy_use(ptr %mem, i32 %c)
  ret void
}
