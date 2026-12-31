; RUN: llc < %s -mtriple=sparc64-linux-gnu -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-linux-gnu -filetype=obj | llvm-dwarfdump --verify -
; RUN: llc < %s -mtriple=sparc64-linux-gnu -filetype=obj | llvm-dwarfdump --name=test --show-children - | FileCheck %s --check-prefix=DWARF

; A switch is a call to the passes, but it does not get a call site entry. A
; variable is not in its register any more after the switch, and a stack slot
; relative to %fp is still valid.

; CHECK-LABEL: test:
; CHECK:         !DEBUG_VALUE: test:n <- [DW_OP_plus_uconst [[SLOT:[0-9]+]]] [$i6+0]
; CHECK:         !DEBUG_VALUE: test:to <- $o0
; CHECK:         .Lfiber_pc0:
; CHECK:         mov -8, %o7
; CHECK-NEXT:    .Lfiber_resume0:
; CHECK-NOT:     !DEBUG_VALUE: test:to <-
; CHECK:         !DEBUG_VALUE: test:result <- $i0
; CHECK:         call use
; CHECK-NEXT:    ldx [%fp+[[SLOT]]], %o0
; CHECK-NOT:     !DEBUG_VALUE: test:to <-

; DWARF: DW_TAG_subprogram
; DWARF: DW_AT_call_all_calls (true)
; The switch ends at 0x48.
; DWARF: [0x0000000000000008, 0x000000000000004c): DW_OP_breg30 I6+2039
; DWARF: DW_AT_name ("n")
; DWARF: DW_TAG_call_site
; DWARF: DW_AT_call_origin ({{.*}} "use")
; DWARF-NOT: DW_TAG_call_site{{$}}

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare !dbg !20 void @use(i64)

define ptr @test(ptr %from, ptr %to, i64 %n) nounwind !dbg !7 {
    #dbg_value(ptr %from, !13, !DIExpression(), !17)
    #dbg_value(ptr %to, !14, !DIExpression(), !17)
    #dbg_value(i64 %n, !15, !DIExpression(), !17)
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from), !dbg !18
    #dbg_value(ptr %result, !16, !DIExpression(), !17)
  call void @use(i64 %n), !dbg !19
  ret ptr %result, !dbg !19
}

!llvm.dbg.cu = !{!0}
!llvm.module.flags = !{!3, !4}

!0 = distinct !DICompileUnit(language: DW_LANG_C11, file: !1, producer: "clang", isOptimized: true, runtimeVersion: 0, emissionKind: FullDebug, enums: !2, splitDebugInlining: false, nameTableKind: None)
!1 = !DIFile(filename: "test.c", directory: "/")
!2 = !{}
!3 = !{i32 7, !"Dwarf Version", i32 5}
!4 = !{i32 2, !"Debug Info Version", i32 3}
!7 = distinct !DISubprogram(name: "test", scope: !1, file: !1, line: 3, type: !8, scopeLine: 3, flags: DIFlagPrototyped | DIFlagAllCallsDescribed, spFlags: DISPFlagDefinition | DISPFlagOptimized, unit: !0, retainedNodes: !12)
!8 = !DISubroutineType(types: !9)
!9 = !{!10, !10, !10, !11}
!10 = !DIDerivedType(tag: DW_TAG_pointer_type, baseType: null, size: 64)
!11 = !DIBasicType(name: "long", size: 64, encoding: DW_ATE_signed)
!12 = !{!13, !14, !15, !16}
!13 = !DILocalVariable(name: "from", arg: 1, scope: !7, file: !1, line: 3, type: !10)
!14 = !DILocalVariable(name: "to", arg: 2, scope: !7, file: !1, line: 3, type: !10)
!15 = !DILocalVariable(name: "n", arg: 3, scope: !7, file: !1, line: 3, type: !11)
!16 = !DILocalVariable(name: "result", scope: !7, file: !1, line: 4, type: !10)
!17 = !DILocation(line: 0, scope: !7)
!18 = !DILocation(line: 4, column: 18, scope: !7)
!19 = !DILocation(line: 5, column: 3, scope: !7)
!20 = !DISubprogram(name: "use", scope: !1, file: !1, line: 2, type: !21, flags: DIFlagPrototyped, spFlags: DISPFlagOptimized)
!21 = !DISubroutineType(types: !22)
!22 = !{null, !11}
