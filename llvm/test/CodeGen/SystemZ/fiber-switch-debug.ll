; RUN: llc < %s -mtriple=s390x-linux-gnu -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -filetype=obj | llvm-dwarfdump --verify -
; RUN: llc < %s -mtriple=s390x-linux-gnu -filetype=obj | llvm-dwarfdump --name=test --show-children - | FileCheck %s --check-prefix=DWARF

; A switch is a call to the passes, but it does not get a call site entry. A
; variable is not in its register any more after the switch.

; CHECK-LABEL: test:
; CHECK:         #DEBUG_VALUE: test:n <- $r4d
; CHECK:         #DEBUG_VALUE: test:n <- $r13d
; CHECK:         larl %r1, .Lfiber_resume0
; CHECK-NEXT:    stg %r15, 0(%r4)
; CHECK-NEXT:    stg %r11, 8(%r4)
; CHECK-NEXT:    stg %r1, 16(%r4)
; CHECK-NEXT:    stg %r12, 24(%r4)
; CHECK-NEXT:    stg %r13, 32(%r4)
; CHECK-NEXT:    lg %r5, 16(%r2)
; CHECK-NEXT:    lg %r11, 8(%r2)
; CHECK-NEXT:    lg %r12, 24(%r2)
; CHECK-NEXT:    lg %r13, 32(%r2)
; CHECK-NEXT:    lghi %r14, 0
; CHECK-NEXT:    lg %r15, 0(%r2)
; CHECK-NEXT:    br %r5
; CHECK-NEXT:    .Lfiber_resume0:
; CHECK-NOT:     #DEBUG_VALUE: test:n <- $r4d
; CHECK:         #DEBUG_VALUE: test:n <- $r2d
; CHECK:         brasl %r14, use@PLT
; CHECK-NOT:     #DEBUG_VALUE: test:n <- $r4d

; DWARF: DW_TAG_subprogram
; DWARF: DW_AT_call_all_calls (true)
; DWARF: DW_TAG_call_site
; DWARF: DW_AT_call_origin ({{.*}} "use")
; DWARF-NOT: DW_TAG_call_site{{$}}

target triple = "s390x-unknown-linux-gnu"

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
