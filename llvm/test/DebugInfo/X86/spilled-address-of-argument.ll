; RUN: llc < %s -mtriple=x86_64-linux-gnu -filetype=obj | llvm-dwarfdump - | FileCheck %s --check-prefix=DWARF
; RUN: sed 's/i32 7, !"Dwarf Version", i32 5/i32 2, !"CodeView", i32 1/' %s \
; RUN:   | llc -mtriple=x86_64-windows-msvc -filetype=obj | llvm-readobj --codeview - \
; RUN:   | FileCheck %s --check-prefix=CODEVIEW

; A struct is passed by reference, and its address is spilled. Debuggers have to
; load the address from the stack and then find the whole struct in memory.

; DWARF:      DW_TAG_formal_parameter
; DWARF-NEXT:   DW_AT_location
; DWARF-NEXT:     DW_OP_breg5 RDI+0
; DWARF-NEXT:     DW_OP_breg6 RBP-{{[0-9]+}}, DW_OP_deref)
; DWARF-NEXT:   DW_AT_name ("s")

; CODEVIEW:      LocalSym {
; CODEVIEW:        VarName: s
; CODEVIEW:      DefRangeRegisterRelSym {
; CODEVIEW:        BaseRegister: RCX
; CODEVIEW:        BasePointerOffset: 0
; CODEVIEW:      DefRangeRegisterRelIndirSym {
; CODEVIEW:        BaseRegister: RBP
; CODEVIEW:        BasePointerOffset: {{-?[0-9]+}}
; CODEVIEW:        OffsetInUDT: 0

define i64 @f(ptr %s) "frame-pointer"="all" !dbg !4 {
    #dbg_value(ptr %s, !9, !DIExpression(DW_OP_deref), !11)
  call void asm sideeffect "", "~{rax},~{rbx},~{rcx},~{rdx},~{rsi},~{rdi},~{r8},~{r9},~{r10},~{r11},~{r12},~{r13},~{r14},~{r15}"(), !dbg !11
  %v = load i64, ptr %s, !dbg !11
  ret i64 %v, !dbg !11
}

!llvm.dbg.cu = !{!0}
!llvm.module.flags = !{!2, !3}

!0 = distinct !DICompileUnit(language: DW_LANG_C11, file: !1, isOptimized: true, emissionKind: FullDebug)
!1 = !DIFile(filename: "f.c", directory: "/")
!2 = !{i32 7, !"Dwarf Version", i32 5}
!3 = !{i32 2, !"Debug Info Version", i32 3}
!4 = distinct !DISubprogram(name: "f", scope: !1, file: !1, line: 1, type: !5, scopeLine: 1, spFlags: DISPFlagDefinition | DISPFlagOptimized, unit: !0)
!5 = !DISubroutineType(types: !6)
!6 = !{!7, !8}
!7 = !DIBasicType(name: "long long", size: 64, encoding: DW_ATE_signed)
!8 = !DICompositeType(tag: DW_TAG_structure_type, name: "S", file: !1, line: 1, size: 192, elements: !10)
!9 = !DILocalVariable(name: "s", arg: 1, scope: !4, file: !1, line: 1, type: !8)
!10 = !{!12, !13, !14}
!11 = !DILocation(line: 1, scope: !4)
!12 = !DIDerivedType(tag: DW_TAG_member, name: "a", scope: !8, file: !1, line: 1, baseType: !7, size: 64)
!13 = !DIDerivedType(tag: DW_TAG_member, name: "b", scope: !8, file: !1, line: 1, baseType: !7, size: 64, offset: 64)
!14 = !DIDerivedType(tag: DW_TAG_member, name: "c", scope: !8, file: !1, line: 1, baseType: !7, size: 64, offset: 128)
