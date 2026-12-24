; RUN: llc < %s -mtriple=x86_64-linux -basic-block-sections=all | FileCheck %s
; RUN: llc < %s -mtriple=x86_64-linux -function-sections -function-splitting=all | FileCheck %s

; A function with a stack check stays in one section, where the linker can find
; the check, the call of __morestack, and the calls of other functions.

; CHECK-LABEL: split:
; CHECK-NOT:     .section
; CHECK:         .size split,

; CHECK-LABEL: ordinary:
; CHECK:         .section
; CHECK:         callq cold

declare void @hot()
declare void @cold()

define void @split(i1 zeroext %x) nounwind "split-stack" !prof !14 {
  br i1 %x, label %likely, label %unlikely, !prof !15

likely:
  call void @hot()
  br label %exit

unlikely:
  call void @cold()
  br label %exit

exit:
  call void @hot()
  ret void
}

define void @ordinary(i1 zeroext %x) nounwind !prof !14 {
  br i1 %x, label %likely, label %unlikely, !prof !15

likely:
  call void @hot()
  br label %exit

unlikely:
  call void @cold()
  br label %exit

exit:
  call void @hot()
  ret void
}

!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ProfileSummary", !1}
!1 = !{!2, !3, !4, !5, !6, !7, !8, !9}
!2 = !{!"ProfileFormat", !"InstrProf"}
!3 = !{!"TotalCount", i64 10000}
!4 = !{!"MaxCount", i64 10}
!5 = !{!"MaxInternalCount", i64 1}
!6 = !{!"MaxFunctionCount", i64 1000}
!7 = !{!"NumCounts", i64 3}
!8 = !{!"NumFunctions", i64 5}
!9 = !{!"DetailedSummary", !10}
!10 = !{!11, !12, !13}
!11 = !{i32 10000, i64 100, i32 1}
!12 = !{i32 999900, i64 100, i32 1}
!13 = !{i32 999999, i64 1, i32 2}
!14 = !{!"function_entry_count", i64 7000}
!15 = !{!"branch_weights", i32 7000, i32 0}
