; RUN: llc < %s -mtriple=arm64-apple-macosx11.0.0 -filetype=obj -o %t.o
; RUN: llvm-objdump --macho --unwind-info %t.o | FileCheck %s
; RUN: llvm-readobj --relocations %t.o | FileCheck %s --check-prefix=RELOC

; macOS unwinds the stack with an entry of a table for each function. A switch
; does not change the frame of the function, so that the entries are the same as
; for a function that calls another one and changes all registers.

; The frame pointer, x19 to x28 and d8 to d15 below it
; CHECK:      start: 0x0 {{ltmp0|_frame_pointer}}
; CHECK-NEXT: length:
; CHECK-NEXT: compact encoding: 0x04000f1f

; CHECK:      _base_pointer
; CHECK-NEXT: length:
; CHECK-NEXT: compact encoding: 0x04000f1f

; The address at which the fiber continues needs no relocation.
; RELOC:      Relocations [
; RELOC-NEXT:   Section __compact_unwind {
; RELOC-NOT:    Section

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define ptr @frame_pointer(ptr %from, ptr %to, ptr %value) uwtable(sync) "frame-pointer"="non-leaf" {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define i32 @base_pointer(ptr %to, i64 %n) uwtable(sync) "frame-pointer"="non-leaf" {
  %from = alloca [6 x ptr], align 64
  %array = alloca i32, i64 %n, align 16
  store volatile i32 42, ptr %array
  %unused = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %result = load volatile i32, ptr %array
  ret i32 %result
}
