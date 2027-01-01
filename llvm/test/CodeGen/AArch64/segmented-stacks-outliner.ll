; RUN: llc < %s -mtriple=aarch64-linux-gnu -enable-machine-outliner=always | FileCheck %s

; The linker adjusts the stack check of a function that calls ordinary code. It
; does not find such a call in an outlined function.

; CHECK-LABEL: split1:
; CHECK:         b ordinary
; CHECK-LABEL: split2:
; CHECK:         b ordinary
; CHECK-LABEL: other1:
; CHECK:         b OUTLINED_FUNCTION_0
; CHECK-LABEL: other2:
; CHECK:         b OUTLINED_FUNCTION_0

declare void @ordinary(i32, i32, i32, i32, i32, i32, i32)

define void @split1(i32 %x) nounwind "split-stack" {
  %y = add i32 %x, 1
  tail call void @ordinary(i32 %y, i32 2, i32 3, i32 4, i32 5, i32 6, i32 7)
  ret void
}

define void @split2(i32 %x) nounwind "split-stack" {
  %y = mul i32 %x, %x
  tail call void @ordinary(i32 %y, i32 2, i32 3, i32 4, i32 5, i32 6, i32 7)
  ret void
}

define void @other1(i32 %x) nounwind {
  %y = add i32 %x, 1
  tail call void @ordinary(i32 %y, i32 2, i32 3, i32 4, i32 5, i32 6, i32 7)
  ret void
}

define void @other2(i32 %x) nounwind {
  %y = mul i32 %x, %x
  tail call void @ordinary(i32 %y, i32 2, i32 3, i32 4, i32 5, i32 6, i32 7)
  ret void
}
