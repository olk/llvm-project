; RUN: llc %s -mtriple=x86_64-linux-gnu -o - | FileCheck %s

; The instructions have no source location. The entry for line 0 at the start of
; the second block still has to refer to an existing file, that of the function.

; CHECK-LABEL: f:
; CHECK:         .loc 0 8 0 prologue_end
; CHECK:         # %call
; CHECK-NEXT:    .loc 0 0 0
; CHECK:         callq next

define void @f(i1 %c) !dbg !4 {
entry:
  br i1 %c, label %call, label %end

call:
  call void @next()
  br label %end

end:
  ret void
}

declare void @next()

!llvm.dbg.cu = !{!0}
!llvm.module.flags = !{!2, !3}

!0 = distinct !DICompileUnit(language: DW_LANG_C11, file: !1, emissionKind: FullDebug)
!1 = !DIFile(filename: "t.c", directory: "/")
!2 = !{i32 7, !"Dwarf Version", i32 5}
!3 = !{i32 2, !"Debug Info Version", i32 3}
!4 = distinct !DISubprogram(name: "f", scope: !1, file: !1, line: 8, type: !5, scopeLine: 8, unit: !0, spFlags: DISPFlagDefinition)
!5 = !DISubroutineType(types: !6)
!6 = !{null}
