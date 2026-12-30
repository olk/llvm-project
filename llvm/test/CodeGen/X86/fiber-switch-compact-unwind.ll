; RUN: llc < %s -mtriple=x86_64-apple-macosx11.0.0 -filetype=obj -o %t.o
; RUN: llvm-objdump --macho --unwind-info %t.o | FileCheck %s
; RUN: llvm-readobj --relocations %t.o | FileCheck %s --check-prefix=RELOC

; macOS unwinds the stack with an entry of a table for each function. A switch
; does not change the frame of the function, so that the entries are the same as
; for a function that calls another one.

; The frame pointer, and five registers below it
; CHECK:      _frame_pointer
; CHECK-NEXT: length:
; CHECK-NEXT: compact encoding: 0x010558d1

; CHECK:      _base_pointer
; CHECK-NEXT: length:
; CHECK-NEXT: compact encoding: 0x010558d1

; No frame pointer, 48 bytes with the return address and five registers
; CHECK:      _frameless
; CHECK-NEXT: length:
; CHECK-NEXT: compact encoding: 0x02061400

; The address at which the fiber continues needs no relocation.
; RELOC:      Relocations [
; RELOC-NEXT:   Section __compact_unwind {
; RELOC-NOT:    Section

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define ptr @frame_pointer(ptr %from, ptr %to, ptr %value) uwtable "frame-pointer"="all" {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define i32 @base_pointer(ptr %to, i64 %n) uwtable "frame-pointer"="all" {
  %from = alloca [6 x ptr], align 64
  %array = alloca i32, i64 %n, align 16
  store volatile i32 42, ptr %array
  %unused = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %result = load volatile i32, ptr %array
  ret i32 %result
}

define ptr @frameless(ptr %from, ptr %to, ptr %value) uwtable {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}
