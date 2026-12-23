; RUN: rm -rf %t && split-file %s %t
; RUN: not llc < %t/varargs.ll -mtriple=x86_64-linux -filetype=null 2>&1 | FileCheck %t/varargs.ll
; RUN: not llc < %t/varargs.ll -mtriple=i686-linux -filetype=null 2>&1 | FileCheck %t/varargs.ll
; RUN: not llc < %t/thunks.ll -mtriple=x86_64-linux -code-model=large -filetype=null 2>&1 | FileCheck %t/thunks.ll
; RUN: not llc < %t/register-args.ll -mtriple=i686-linux -filetype=null 2>&1 | FileCheck %t/register-args.ll
; RUN: not llc < %t/pop-x64.ll -mtriple=x86_64-linux -tailcallopt -filetype=null 2>&1 | FileCheck %t/pop-x64.ll
; RUN: not llc < %t/pop-x86.ll -mtriple=i686-linux -filetype=null 2>&1 | FileCheck %t/pop-x86.ll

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

;--- pop-x64.ll
; CHECK: error: {{.*}}in function pop {{.*}}: segmented stacks do not support functions that pop 8 bytes of arguments
; CHECK-NOT: error:

declare void @dummy_use(ptr)

define fastcc void @pop(i64, i64, i64, i64, i64, i64, i64 %a) "split-stack" {
  %mem = alloca i64
  store i64 %a, ptr %mem
  call void @dummy_use(ptr %mem)
  ret void
}

;--- pop-x86.ll
; CHECK: error: {{.*}}in function pop {{.*}}: segmented stacks do not support functions that pop 65536 bytes of arguments
; CHECK-NOT: error:

declare void @dummy_use(ptr)

define x86_stdcallcc void @pop(ptr byval([65536 x i8]) %a) "split-stack" {
  %mem = alloca i32
  call void @dummy_use(ptr %mem)
  ret void
}
