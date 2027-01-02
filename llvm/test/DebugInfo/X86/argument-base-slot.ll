; RUN: llc < %s -mtriple=x86_64-linux-gnu -filetype=obj | llvm-dwarfdump - | FileCheck %s --check-prefix=X64
; RUN: llc < %s -mtriple=i386-linux-gnu -filetype=obj | llvm-dwarfdump - | FileCheck %s --check-prefix=X86

; The inline assembly overwrites the base pointer. The frame pointer then points
; to the realigned stack, and the slot below it has an address that is at a fixed
; distance from the arguments. Debuggers have to read this slot to find them.

; X64:      DW_TAG_formal_parameter
; X64-NEXT:   DW_AT_location (DW_OP_fbreg -8, DW_OP_deref, DW_OP_plus_uconst 0x10)
; X64-NEXT:   DW_AT_name ("s")
; X64:      DW_TAG_formal_parameter
; X64-NEXT:   DW_AT_location (DW_OP_fbreg -8, DW_OP_deref, DW_OP_plus_uconst 0x18)
; X64-NEXT:   DW_AT_name ("x")

; X86:      DW_TAG_formal_parameter
; X86-NEXT:   DW_AT_location (DW_OP_fbreg -4, DW_OP_deref, DW_OP_plus_uconst 0x8)
; X86-NEXT:   DW_AT_name ("s")
; X86:      DW_TAG_formal_parameter
; X86-NEXT:   DW_AT_location (DW_OP_fbreg -4, DW_OP_deref, DW_OP_plus_uconst 0x20)
; X86-NEXT:   DW_AT_name ("x")

define fastcc i32 @f(i32 %n, ptr byval([2 x i32]) align 4 %s, i32 %1, i32 %2, i32 %3, i32 %4, i32 %5, i32 %x) !dbg !4 {
  %buf = alloca [64 x i8], align 64
    #dbg_declare(ptr %s, !9, !DIExpression(), !11)
    #dbg_value(i32 %x, !10, !DIExpression(), !11)
  %vla = alloca i8, i32 %n, !dbg !11
  call void asm sideeffect "# $0 $1", "r,r,~{rbx},~{esi}"(ptr %buf, ptr %vla), !dbg !11
  %a = load i32, ptr %s, !dbg !11
  %r = add i32 %a, %x, !dbg !11
  ret i32 %r, !dbg !11
}

!llvm.dbg.cu = !{!0}
!llvm.module.flags = !{!2, !3}

!0 = distinct !DICompileUnit(language: DW_LANG_C11, file: !1, isOptimized: true, emissionKind: FullDebug)
!1 = !DIFile(filename: "f.c", directory: "/")
!2 = !{i32 7, !"Dwarf Version", i32 5}
!3 = !{i32 2, !"Debug Info Version", i32 3}
!4 = distinct !DISubprogram(name: "f", scope: !1, file: !1, line: 1, type: !5, scopeLine: 1, spFlags: DISPFlagLocalToUnit | DISPFlagDefinition | DISPFlagOptimized, unit: !0)
!5 = !DISubroutineType(types: !6)
!6 = !{!7, !8, !7}
!7 = !DIBasicType(name: "int", size: 32, encoding: DW_ATE_signed)
!8 = !DICompositeType(tag: DW_TAG_array_type, baseType: !7, size: 64, elements: !12)
!9 = !DILocalVariable(name: "s", arg: 2, scope: !4, file: !1, line: 1, type: !8)
!10 = !DILocalVariable(name: "x", arg: 3, scope: !4, file: !1, line: 1, type: !7)
!11 = !DILocation(line: 1, scope: !4)
!12 = !{!13}
!13 = !DISubrange(count: 2)
