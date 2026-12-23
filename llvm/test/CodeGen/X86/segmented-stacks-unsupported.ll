; RUN: rm -rf %t && split-file %s %t
; RUN: not llc < %t/varargs.ll -mtriple=x86_64-linux -filetype=null 2>&1 | FileCheck %t/varargs.ll
; RUN: not llc < %t/varargs.ll -mtriple=i686-linux -filetype=null 2>&1 | FileCheck %t/varargs.ll
; RUN: not llc < %t/thunks.ll -mtriple=x86_64-linux -code-model=large -filetype=null 2>&1 | FileCheck %t/thunks.ll
; RUN: not llc < %t/register-args.ll -mtriple=i686-linux -filetype=null 2>&1 | FileCheck %t/register-args.ll
; RUN: not llc < %t/calling-convs.ll -mtriple=x86_64-linux -filetype=null 2>&1 | FileCheck %t/calling-convs.ll
; RUN: not llc < %t/return.ll -mtriple=x86_64-linux -filetype=null 2>&1 | FileCheck %t/return.ll
; RUN: not llc < %t/return.ll -mtriple=i686-linux -filetype=null 2>&1 | FileCheck %t/return.ll
; RUN: not llc < %t/pop-x64.ll -mtriple=x86_64-linux -tailcallopt -filetype=null 2>&1 | FileCheck %t/pop-x64.ll
; RUN: not llc < %t/pop-x86.ll -mtriple=i686-linux -filetype=null 2>&1 | FileCheck %t/pop-x86.ll

; Functions that the split-stack prologue does not support are errors.

;--- varargs.ll
; CHECK: error: {{.*}}in function varargs_nest {{.*}}: segmented stacks need {{R10|ECX}} to access variadic arguments, but it holds an argument
; CHECK: error: {{.*}}in function forward {{.*}}: segmented stacks do not support functions that forward variadic arguments and need {{[0-9]+}} bytes of stack
; CHECK-NOT: error:

declare void @llvm.va_start.p0(ptr)
declare void @dummy_use(ptr)
declare void @callee(ptr, ...)

define void @varargs_nest(ptr nest %chain, ...) "split-stack" {
  %args = alloca [24 x i8], align 16
  call void @llvm.va_start.p0(ptr %args)
  call void @dummy_use(ptr %args)
  call void @dummy_use(ptr %chain)
  ret void
}

define void @forward(ptr %this, ...) "split-stack" {
  %mem = alloca [250 x i8]
  call void @dummy_use(ptr %mem)
  musttail call void (ptr, ...) @callee(ptr %this, ...)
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

;--- calling-convs.ll
; CHECK: error: {{.*}}in function preserve_most {{.*}}: segmented stacks do not support this calling convention
; CHECK: error: {{.*}}in function win64 {{.*}}: segmented stacks do not support this calling convention
; CHECK: error: {{.*}}in function swift {{.*}}: segmented stacks do not support this calling convention
; CHECK: error: {{.*}}in function cold {{.*}}: segmented stacks do not support this calling convention
; CHECK: error: {{.*}}in function no_caller_saved_registers {{.*}}: segmented stacks do not support this calling convention
; CHECK-NOT: error:

declare void @dummy_use(ptr)

define preserve_mostcc void @preserve_most() "split-stack" {
  %mem = alloca i32
  call void @dummy_use(ptr %mem)
  ret void
}

define win64cc void @win64() "split-stack" {
  %mem = alloca i32
  call void @dummy_use(ptr %mem)
  ret void
}

define swiftcc void @swift() "split-stack" {
  %mem = alloca i32
  call void @dummy_use(ptr %mem)
  ret void
}

define coldcc void @cold() "split-stack" {
  %mem = alloca i32
  call void @dummy_use(ptr %mem)
  ret void
}

define void @no_caller_saved_registers() "split-stack" "no_caller_saved_registers" {
  %mem = alloca i32
  store volatile i32 0, ptr %mem
  ret void
}

; This function needs no check.
define preserve_mostcc void @no_frame() "split-stack" {
  ret void
}

;--- return.ll
; CHECK: error: {{.*}}in function three_registers {{.*}}: segmented stacks do not support return values in more than two registers
; CHECK-NOT: error:

define fastcc { i32, i32, i32 } @three_registers() "split-stack" {
  %mem = alloca { i32, i32, i32 }
  store volatile i32 0, ptr %mem
  %result = load { i32, i32, i32 }, ptr %mem
  ret { i32, i32, i32 } %result
}

define fastcc { i32, i32 } @two_registers() "split-stack" {
  %mem = alloca { i32, i32 }
  store volatile i32 0, ptr %mem
  %result = load { i32, i32 }, ptr %mem
  ret { i32, i32 } %result
}
