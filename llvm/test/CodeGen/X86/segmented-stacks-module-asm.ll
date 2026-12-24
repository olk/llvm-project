; RUN: llc < %s -mtriple=x86_64-linux | FileCheck %s

; A function in module-level assembly has no stack check. Without the second note
; section, linkers would report an error if it calls ordinary code.

; CHECK:      .section ".note.GNU-split-stack","",@progbits
; CHECK-NEXT: .section ".note.GNU-no-split-stack","",@progbits

module asm ".type trampoline,@function"
module asm "trampoline:"
module asm "  callq *%rbx"
module asm "  callq _exit"
module asm ".size trampoline, .-trampoline"

declare void @g()

define void @f() "split-stack" {
  call void @g()
  ret void
}
