; RUN: opt < %s -mtriple=mipsel-linux-gnu -mcpu=mips32r2 -S -passes=inline | FileCheck %s
; RUN: opt < %s -mtriple=mipsel-linux-gnu -mcpu=mips32r2 -S -passes='cgscc(inline)' | FileCheck %s

; MIPS16 and microMIPS code cannot contain all instructions of a function with
; another encoding, so that such functions are not inlined.

define i32 @normal() {
  %r = call i32 @external()
  ret i32 %r
}

define i32 @mips16() "mips16" {
  %r = call i32 @external()
  ret i32 %r
}

define i32 @micromips() "micromips" {
  %r = call i32 @external()
  ret i32 %r
}

declare i32 @external()

define i32 @normal_caller() {
; CHECK-LABEL: @normal_caller(
; CHECK-NEXT:    call i32 @external()
; CHECK-NEXT:    call i32 @mips16()
; CHECK-NEXT:    call i32 @micromips()
  %a = call i32 @normal()
  %b = call i32 @mips16()
  %c = call i32 @micromips()
  %d = add i32 %a, %b
  %e = add i32 %d, %c
  ret i32 %e
}

define i32 @mips16_caller() "mips16" {
; CHECK-LABEL: @mips16_caller(
; CHECK-NEXT:    call i32 @normal()
; CHECK-NEXT:    call i32 @external()
; CHECK-NEXT:    call i32 @micromips()
  %a = call i32 @normal()
  %b = call i32 @mips16()
  %c = call i32 @micromips()
  %d = add i32 %a, %b
  %e = add i32 %d, %c
  ret i32 %e
}

define i32 @micromips_caller() "micromips" {
; CHECK-LABEL: @micromips_caller(
; CHECK-NEXT:    call i32 @normal()
; CHECK-NEXT:    call i32 @mips16()
; CHECK-NEXT:    call i32 @external()
  %a = call i32 @normal()
  %b = call i32 @mips16()
  %c = call i32 @micromips()
  %d = add i32 %a, %b
  %e = add i32 %d, %c
  ret i32 %e
}
