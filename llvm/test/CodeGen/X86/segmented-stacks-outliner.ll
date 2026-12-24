; RUN: llc < %s -mtriple=x86_64-linux -enable-machine-outliner=always | FileCheck %s

; The linker adjusts the stack check of a function that calls ordinary code. It
; does not find such a call in an outlined function.

; CHECK-LABEL: split1:
; CHECK:         jmp ordinary
; CHECK-LABEL: split2:
; CHECK:         jmp ordinary
; CHECK-LABEL: other1:
; CHECK:         jmp OUTLINED_FUNCTION_0
; CHECK-LABEL: other2:
; CHECK:         jmp OUTLINED_FUNCTION_0

@global = external global [8 x i32]

declare void @ordinary(i32, i32, i32, i32)

define void @split1(i32 %x) nounwind "split-stack" {
  store volatile i32 %x, ptr @global
  tail call void @ordinary(i32 1, i32 2, i32 3, i32 4)
  ret void
}

define void @split2(i32 %x) nounwind "split-stack" {
  %y = add i32 %x, 1
  store volatile i32 %y, ptr @global
  tail call void @ordinary(i32 1, i32 2, i32 3, i32 4)
  ret void
}

define void @other1(i32 %x) nounwind {
  store volatile i32 %x, ptr @global
  tail call void @ordinary(i32 1, i32 2, i32 3, i32 4)
  ret void
}

define void @other2(i32 %x) nounwind {
  %y = add i32 %x, 1
  store volatile i32 %y, ptr @global
  tail call void @ordinary(i32 1, i32 2, i32 3, i32 4)
  ret void
}
