; RUN: rm -rf %t && split-file %s %t
; RUN: not llc < %t/varargs.ll -mtriple=x86_64-linux -filetype=null 2>&1 | FileCheck %t/varargs.ll
; RUN: not llc < %t/varargs.ll -mtriple=i686-linux -filetype=null 2>&1 | FileCheck %t/varargs.ll
; RUN: not llc < %t/thunks.ll -mtriple=x86_64-linux -code-model=large -filetype=null 2>&1 | FileCheck %t/thunks.ll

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
