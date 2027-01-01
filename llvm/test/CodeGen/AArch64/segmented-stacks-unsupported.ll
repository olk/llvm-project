; RUN: rm -rf %t && split-file %s %t
; RUN: not llc < %t/platform.ll -mtriple=aarch64-linux-android -filetype=null 2>&1 | FileCheck %t/platform.ll
; RUN: not llc < %t/platform.ll -mtriple=aarch64-linux-musl -filetype=null 2>&1 | FileCheck %t/platform.ll
; RUN: not llc < %t/platform.ll -mtriple=aarch64-linux-gnu_ilp32 -filetype=null 2>&1 | FileCheck %t/platform.ll
; RUN: not llc < %t/platform.ll -mtriple=aarch64-linux-pauthtest -filetype=null 2>&1 | FileCheck %t/platform.ll
; RUN: not llc < %t/platform.ll -mtriple=aarch64-freebsd -filetype=null 2>&1 | FileCheck %t/platform.ll
; RUN: not llc < %t/platform.ll -mtriple=arm64-apple-macosx -filetype=null 2>&1 | FileCheck %t/platform.ll
; RUN: not llc < %t/platform.ll -mtriple=aarch64-windows -filetype=null 2>&1 | FileCheck %t/platform.ll
; RUN: not llc < %t/functions.ll -mtriple=aarch64-linux-gnu -filetype=null 2>&1 | FileCheck %t/functions.ll
; RUN: not llc < %t/call-saved.ll -mtriple=aarch64-linux-gnu -filetype=null 2>&1 | FileCheck %t/call-saved.ll
; RUN: not llc < %t/reserved.ll -mtriple=aarch64-linux-gnu -filetype=null 2>&1 | FileCheck %t/reserved.ll
; RUN: not llc < %t/streaming-alloca.ll -mtriple=aarch64-linux-gnu -filetype=null 2>&1 | FileCheck %t/streaming-alloca.ll
; RUN: not llc < %t/pop.ll -mtriple=aarch64-linux-gnu -tailcallopt -filetype=null 2>&1 | FileCheck %t/pop.ll

; Functions that __morestack cannot call are errors, and so are dynamic allocas
; that would call libgcc in streaming mode.

;--- platform.ll
; CHECK: error: {{.*}}in function split {{.*}}: segmented stacks are not supported on this platform
; CHECK-NOT: error:

declare void @dummy_use(ptr)

define void @split() "split-stack" {
  %mem = alloca i32
  call void @dummy_use(ptr %mem)
  ret void
}

define void @ordinary() {
  ret void
}

;--- functions.ll
; CHECK: error: {{.*}}in function preserve_most {{.*}}: segmented stacks do not support this calling convention
; CHECK: error: {{.*}}in function preserve_none {{.*}}: segmented stacks do not support this calling convention
; CHECK: error: {{.*}}in function swift {{.*}}: segmented stacks do not support this calling convention
; CHECK: error: {{.*}}in function three_registers {{.*}}: segmented stacks do not support return values in more than two general-purpose registers
; CHECK: error: {{.*}}in function three_registers_tail {{.*}}: segmented stacks do not support return values in more than two general-purpose registers
; CHECK: error: {{.*}}in function sve_argument {{.*}}: segmented stacks do not support arguments or return values in SVE registers
; CHECK: error: {{.*}}in function sve_result {{.*}}: segmented stacks do not support arguments or return values in SVE registers
; CHECK: error: {{.*}}in function streaming {{.*}}: segmented stacks do not support functions with a streaming or streaming-compatible interface
; CHECK: error: {{.*}}in function streaming_compatible {{.*}}: segmented stacks do not support functions with a streaming or streaming-compatible interface
; CHECK: error: {{.*}}in function shared_za {{.*}}: segmented stacks do not support functions that use the ZA or ZT0 state of their callers
; CHECK: error: {{.*}}in function shared_zt0 {{.*}}: segmented stacks do not support functions that use the ZA or ZT0 state of their callers
; CHECK: error: {{.*}}in function agnostic_za {{.*}}: segmented stacks do not support functions that use the ZA or ZT0 state of their callers
; CHECK: error: {{.*}}in function forward {{.*}}: segmented stacks do not support functions that forward variadic arguments and need {{[0-9]+}} bytes of stack
; CHECK: error: {{.*}}in function load_hardening {{.*}}: segmented stacks do not support speculative load hardening
; CHECK: error: {{.*}}in function shadow_call_stack {{.*}}: segmented stacks do not support a shadow call stack
; CHECK-NOT: error:

declare void @dummy_use(ptr)
declare { i64, i64, i64 } @three()
declare void @variadic(ptr, ...)

define preserve_mostcc void @preserve_most() "split-stack" {
  %mem = alloca i32
  call void @dummy_use(ptr %mem)
  ret void
}

define preserve_nonecc void @preserve_none() "split-stack" {
  %mem = alloca i32
  call void @dummy_use(ptr %mem)
  ret void
}

define swiftcc void @swift() "split-stack" {
  %mem = alloca i32
  call void @dummy_use(ptr %mem)
  ret void
}

define { i64, i64, i64 } @three_registers() "split-stack" {
  %mem = alloca { i64, i64, i64 }
  call void @dummy_use(ptr %mem)
  %result = load { i64, i64, i64 }, ptr %mem
  ret { i64, i64, i64 } %result
}

define { i64, i64, i64 } @three_registers_tail() "split-stack" {
  %result = musttail call { i64, i64, i64 } @three()
  ret { i64, i64, i64 } %result
}

define void @sve_argument(<vscale x 4 x i32> %a) "split-stack" "target-features"="+sve" {
  %mem = alloca <vscale x 4 x i32>
  store volatile <vscale x 4 x i32> %a, ptr %mem
  ret void
}

define <vscale x 16 x i1> @sve_result() "split-stack" "target-features"="+sve" {
  %mem = alloca <vscale x 16 x i1>
  call void @dummy_use(ptr %mem)
  %result = load <vscale x 16 x i1>, ptr %mem
  ret <vscale x 16 x i1> %result
}

define void @streaming() "split-stack" "aarch64_pstate_sm_enabled" "target-features"="+sme" {
  %mem = alloca i32
  store volatile i32 0, ptr %mem
  ret void
}

define void @streaming_compatible() "split-stack" "aarch64_pstate_sm_compatible" {
  %mem = alloca i32
  store volatile i32 0, ptr %mem
  ret void
}

define void @shared_za() "split-stack" "aarch64_inout_za" "target-features"="+sme" {
  %mem = alloca i32
  store volatile i32 0, ptr %mem
  ret void
}

define void @shared_zt0() "split-stack" "aarch64_in_zt0" "target-features"="+sme2" {
  %mem = alloca i32
  store volatile i32 0, ptr %mem
  ret void
}

define void @agnostic_za() "split-stack" "aarch64_za_state_agnostic" {
  %mem = alloca i32
  store volatile i32 0, ptr %mem
  ret void
}

define void @forward(ptr %this, ...) "split-stack" {
  %mem = alloca [1000 x i8]
  call void @dummy_use(ptr %mem)
  musttail call void (ptr, ...) @variadic(ptr %this, ...)
  ret void
}

define void @load_hardening() "split-stack" speculative_load_hardening {
  %mem = alloca i32
  store volatile i32 0, ptr %mem
  ret void
}

define void @shadow_call_stack() "split-stack" shadowcallstack "target-features"="+reserve-x18" {
  %mem = alloca i32
  call void @dummy_use(ptr %mem)
  ret void
}

; A function without a check can have any calling convention.
define preserve_mostcc void @no_frame() "split-stack" {
  ret void
}

; These return values fit.
define { i64, i64 } @two_registers() "split-stack" {
  %mem = alloca { i64, i64 }
  call void @dummy_use(ptr %mem)
  %result = load { i64, i64 }, ptr %mem
  ret { i64, i64 } %result
}

define { i64, double, i64, <2 x double>, <4 x float> } @vector_registers() "split-stack" {
  %mem = alloca { i64, double, i64, <2 x double>, <4 x float> }
  call void @dummy_use(ptr %mem)
  %result = load { i64, double, i64, <2 x double>, <4 x float> }, ptr %mem
  ret { i64, double, i64, <2 x double>, <4 x float> } %result
}

define [9 x i64] @in_memory() "split-stack" {
  %mem = alloca [9 x i64]
  call void @dummy_use(ptr %mem)
  %result = load [9 x i64], ptr %mem
  ret [9 x i64] %result
}

;--- call-saved.ll
; CHECK: error: {{.*}}in function call_saved {{.*}}: segmented stacks do not support additional callee-saved registers
; CHECK-NOT: error:

define void @call_saved() "split-stack" "target-features"="+call-saved-x9" {
  %mem = alloca i32
  store volatile i32 0, ptr %mem
  ret void
}

;--- reserved.ll
; CHECK: error: {{.*}}in function reserved {{.*}}: segmented stacks need X11, but it is a reserved register
; CHECK: error: {{.*}}in function reserved_varargs {{.*}}: segmented stacks need X9, but it is a reserved register
; CHECK-NOT: error:

declare void @llvm.va_start.p0(ptr)

define void @reserved() "split-stack" "target-features"="+reserve-x11" {
  %mem = alloca i32
  store volatile i32 0, ptr %mem
  ret void
}

define void @reserved_varargs(...) "split-stack" "target-features"="+reserve-x9" {
  %args = alloca [32 x i8], align 8
  call void @llvm.va_start.p0(ptr %args)
  ret void
}

; Only variadic functions use X9.
define void @reserved_x9() "split-stack" "target-features"="+reserve-x9" {
  %mem = alloca i32
  store volatile i32 0, ptr %mem
  ret void
}

define void @unrelated() "split-stack" "target-features"="+reserve-x13" {
  %mem = alloca i32
  store volatile i32 0, ptr %mem
  ret void
}

;--- streaming-alloca.ll
; CHECK: error: {{.*}}in function locally_streaming {{.*}}: segmented stacks do not support dynamic allocas in streaming mode
; CHECK-NOT: error:

define void @locally_streaming(i64 %n) "split-stack" "aarch64_pstate_sm_body" "target-features"="+sme" {
  %mem = alloca i8, i64 %n
  store volatile i8 0, ptr %mem
  ret void
}

define void @locally_streaming_fixed() "split-stack" "aarch64_pstate_sm_body" "target-features"="+sme" {
  %mem = alloca i32
  store volatile i32 0, ptr %mem
  ret void
}

;--- pop.ll
; CHECK: error: {{.*}}in function pop {{.*}}: segmented stacks do not support functions that pop 16 bytes of arguments
; CHECK-NOT: error:

declare void @dummy_use(ptr)

define fastcc void @pop([8 x i64], i64 %a) "split-stack" {
  %mem = alloca i64
  store i64 %a, ptr %mem
  call void @dummy_use(ptr %mem)
  ret void
}
