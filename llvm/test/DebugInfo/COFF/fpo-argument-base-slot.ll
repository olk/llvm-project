; RUN: llc < %s -mtriple=i686-windows-msvc | FileCheck %s
; RUN: llc < %s -mtriple=i686-windows-msvc -filetype=obj | llvm-readobj --codeview - | FileCheck %s --check-prefix=OBJ

; The inline assembly overwrites ESI, so the prologue copies the return address and
; the old frame pointer to the realigned stack, and saves the address of the
; originals below the new frame pointer. Debuggers have to find the copies and the
; saved registers. The stack pointer of the caller is above the originals.

; CHECK-LABEL: _f:
; CHECK:         .cv_fpo_proc _f 4
; CHECK:         pushl %ebp
; CHECK-NEXT:    .cv_fpo_pushreg %ebp
; CHECK-NEXT:    movl %esp, %ebp
; CHECK-NEXT:    .cv_fpo_setframe %ebp{{$}}
; CHECK-NEXT:    andl $-64, %esp
; CHECK-NEXT:    pushl 4(%ebp)
; CHECK-NEXT:    pushl (%ebp)
; CHECK-NEXT:    pushl %ebp
; CHECK-NEXT:    leal 4(%esp), %ebp
; CHECK-NEXT:    .cv_fpo_setframe %ebp, 4{{$}}
; CHECK-NEXT:    .cv_fpo_stackalloc 4
; CHECK-NEXT:    pushl %esi
; CHECK-NEXT:    .cv_fpo_pushreg %esi
; CHECK:         .cv_fpo_endprologue
; CHECK:         .cv_fpo_endproc

; OBJ:      $T0 .raSearch =
; OBJ:      $T0 .raSearch =
; OBJ:      $T0 $ebp 4 + =
; OBJ-NEXT: $eip $T0 ^ =
; OBJ-NEXT: $esp $T0 4 + =
; OBJ-NEXT: $ebp $T0 4 - ^ =
; OBJ:      $T0 $ebp 4 + =
; OBJ-NEXT: $eip $T0 ^ =
; OBJ-NEXT: $esp $ebp 4 - ^ 8 + =
; OBJ-NEXT: $ebp $T0 4 - ^ =
; OBJ:      $T0 $ebp 4 + =
; OBJ-NEXT: $eip $T0 ^ =
; OBJ-NEXT: $esp $ebp 4 - ^ 8 + =
; OBJ-NEXT: $ebp $T0 4 - ^ =
; OBJ-NEXT: $esi $T0 12 - ^ =
; OBJ-NOT:  $T0

define void @f(i32 %n) nounwind !dbg !4 {
  %buf = alloca [16 x i8], align 64
  %vla = alloca i8, i32 %n
  call void asm sideeffect "# $0 $1", "r,r,~{esi}"(ptr %buf, ptr %vla), !dbg !7
  ret void, !dbg !7
}

!llvm.dbg.cu = !{!0}
!llvm.module.flags = !{!2, !3}

!0 = distinct !DICompileUnit(language: DW_LANG_C11, file: !1, isOptimized: true, emissionKind: FullDebug)
!1 = !DIFile(filename: "f.c", directory: "/")
!2 = !{i32 2, !"CodeView", i32 1}
!3 = !{i32 2, !"Debug Info Version", i32 3}
!4 = distinct !DISubprogram(name: "f", scope: !1, file: !1, line: 1, type: !5, scopeLine: 1, spFlags: DISPFlagDefinition | DISPFlagOptimized, unit: !0)
!5 = !DISubroutineType(types: !6)
!6 = !{null}
!7 = !DILocation(line: 1, scope: !4)
