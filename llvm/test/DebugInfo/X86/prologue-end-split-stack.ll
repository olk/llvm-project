; RUN: llc -O0 %s -mtriple=x86_64-linux-gnu -o - | FileCheck %s --check-prefixes=CHECK,LOOP
; RUN: llc %s -mtriple=x86_64-linux-gnu -o - | FileCheck %s
; RUN: llc -O0 %s -mtriple=i386-linux-gnu -o - | FileCheck %s
; RUN: llc %s -mtriple=i386-linux-gnu -o - | FileCheck %s

; CHECK-LABEL: caller:
; CHECK:         .loc 0 2 0
; CHECK-NOT:     .loc
; CHECK:         {{jbe|ja}}
; CHECK-NOT:     .loc
; CHECK:         sub{{[lq]}} ${{[0-9]+}}, %{{[er]}}sp
; CHECK-NOT:     .loc
; CHECK:         .loc 0 4 10 prologue_end
; CHECK-NOT:     prologue_end
; CHECK:         call{{[lq]}} func

; The check of the stack limit precedes the prologue. Debuggers use prologue_end
; for breakpoints, so it must not be at the check. Both belong to the line of the
; function.

; int func(char *);
; int caller(int a) {
;   char buf[3000];
;   return func(buf);
; }

define i32 @caller(i32 %a) "split-stack" !dbg !4 {
entry:
  %buf = alloca [3000 x i8]
  %call = call i32 @func(ptr %buf), !dbg !8
  ret i32 %call, !dbg !9
}

; The prologue can end in a loop that follows.

; LOOP-LABEL:  loop:
; LOOP:          .loc 0 12 0
; LOOP-NOT:      .loc
; LOOP:          movl %edi, {{[0-9]+}}(%rsp)
; LOOP-NOT:      .loc
; LOOP:          .loc 0 14 5 prologue_end
; LOOP-NEXT:     call{{[lq]}} next

define void @loop(i32 %a) "split-stack" !dbg !13 {
entry:
  %mem = alloca i32
  store i32 %a, ptr %mem
  br label %loop

loop:
  call void @next(), !dbg !14
  br label %loop
}

declare void @next()

; Without a source location behind the prologue, prologue_end has the scope line.

; CHECK-LABEL: no_location:
; CHECK:         .loc 0 8 0
; CHECK-NOT:     prologue_end
; CHECK:         {{jbe|ja}}
; CHECK-NOT:     prologue_end
; CHECK:         sub{{[lq]}} ${{[0-9]+}}, %{{[er]}}sp
; CHECK:         .loc 0 8 0 prologue_end
; CHECK:         call{{[lq]}} func

define void @no_location() "split-stack" !dbg !10 {
  %buf = alloca [3000 x i8]
  %call = call i32 @func(ptr %buf)
  ret void
}

declare i32 @func(ptr)

!llvm.dbg.cu = !{!0}
!llvm.module.flags = !{!2, !3}

!0 = distinct !DICompileUnit(language: DW_LANG_C99, file: !1, emissionKind: FullDebug)
!1 = !DIFile(filename: "foo.c", directory: "/tmp")
!2 = !{i32 7, !"Dwarf Version", i32 5}
!3 = !{i32 2, !"Debug Info Version", i32 3}
!4 = distinct !DISubprogram(name: "caller", scope: !1, file: !1, line: 2, type: !5, scopeLine: 2, unit: !0, spFlags: DISPFlagDefinition)
!5 = !DISubroutineType(types: !6)
!6 = !{!7, !7}
!7 = !DIBasicType(name: "int", size: 32, encoding: DW_ATE_signed)
!8 = !DILocation(line: 4, column: 10, scope: !4)
!9 = !DILocation(line: 4, column: 3, scope: !4)
!10 = distinct !DISubprogram(name: "no_location", scope: !1, file: !1, line: 7, type: !11, scopeLine: 8, unit: !0, spFlags: DISPFlagDefinition)
!11 = !DISubroutineType(types: !12)
!12 = !{null}
!13 = distinct !DISubprogram(name: "loop", scope: !1, file: !1, line: 12, type: !11, scopeLine: 12, unit: !0, spFlags: DISPFlagDefinition)
!14 = !DILocation(line: 14, column: 5, scope: !13)
