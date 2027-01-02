; RUN: llc < %s -mtriple=i686-windows-msvc -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=i686-windows-msvc -stop-after=x86-argument-stack-slot | FileCheck %s --check-prefix=MIR

; The functions realign the stack for %buf, the size of %vla is not known, and the
; inline assembly overwrites ESI, so ESI cannot be the base pointer.

declare void @may_throw()
declare i32 @__CxxFrameHandler3(...)
declare ptr @llvm.localaddress()

; The catch block is a funclet. Only the function itself saves the address of its
; arguments. The funclet has an ordinary prologue and gets the frame pointer of
; the function from the address of the registration node.

; MIR-LABEL: name: catch_block
; MIR:       fixedStack:
; MIR:         type: spill-slot, offset: -12
; CHECK-LABEL: _catch_block:
; CHECK:         pushl %ebp
; CHECK-NEXT:    movl %esp, %ebp
; CHECK-NEXT:    andl $-64, %esp
; CHECK-NEXT:    pushl 4(%ebp)
; CHECK-NEXT:    pushl (%ebp)
; CHECK-NEXT:    pushl %ebp
; CHECK-NEXT:    leal 4(%esp), %ebp
; CHECK:         leal -[[BUF:[0-9]+]](%ebp), %ecx
; CHECK-NEXT:    #APP
; CHECK-LABEL: "?catch$
; CHECK:         pushl %ebp
; CHECK-NEXT:    addl ${{[0-9]+}}, %ebp
; CHECK-NEXT:    movl %esp, -{{[0-9]+}}(%ebp)
; CHECK:         movl %{{e[a-z]+}}, -[[BUF]](%ebp)
; CHECK-NEXT:    movl $LBB{{[0-9_]+}}, %eax
; CHECK-NEXT:    popl %ebp
; CHECK-NEXT:    retl
define i32 @catch_block(i32 %n) personality ptr @__CxxFrameHandler3 {
entry:
  %buf = alloca [16 x i8], align 64
  %vla = alloca i8, i32 %n
  call void asm sideeffect "# $0 $1", "r,r,~{esi}"(ptr %buf, ptr %vla)
  invoke void @may_throw()
          to label %exit unwind label %dispatch

dispatch:
  %switch = catchswitch within none [label %catch] unwind to caller

catch:
  %pad = catchpad within %switch [ptr null, i32 64, ptr null]
  store i32 %n, ptr %buf
  catchret from %pad to label %exit

exit:
  %r = load i32, ptr %buf
  ret i32 %r
}

; Instruction selection replaces this intrinsic by the base pointer, so the
; function has to keep it.
; MIR-LABEL: name: local_address
; MIR:       fixedStack:
; MIR-NOT:     type: spill-slot
; MIR:       body:
; MIR:         COPY $esi
define ptr @local_address(i32 %n) nounwind {
  %buf = alloca [16 x i8], align 64
  %vla = alloca i8, i32 %n
  call void asm sideeffect "# $0 $1", "r,r,~{esi}"(ptr %buf, ptr %vla)
  %address = call ptr @llvm.localaddress()
  ret ptr %address
}
