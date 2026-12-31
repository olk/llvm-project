; RUN: llc < %s -mtriple=sparc64-linux-gnu -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-linux-gnu -relocation-model=pic -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-linux-gnu -mcpu=niagara4 -verify-machineinstrs | FileCheck %s

; A switch preserves only %sp, %fp and %i7. A call also preserves the local and
; the in registers, because the function that is called gets another register
; window, but a switch stays in the window of the function.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define void @window_values(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: window_values:
; CHECK:       ! set
; CHECK-DAG:   stx %l0, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %l1, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %l2, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %l3, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %l4, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %l5, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %l6, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %l7, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %i0, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %i1, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %i2, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %i3, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %i4, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %i5, [%fp+{{[0-9]+}}]
; CHECK:       .Lfiber_pc0:
; CHECK:       .Lfiber_resume0:
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %l0
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %l1
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %l2
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %l3
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %l4
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %l5
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %l6
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %l7
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %i0
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %i1
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %i2
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %i3
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %i4
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %i5
; CHECK:       ! use
  %v = call { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } asm sideeffect "! set", "={l0},={l1},={l2},={l3},={l4},={l5},={l6},={l7},={i0},={i1},={i2},={i3},={i4},={i5}"()
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v0 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 0
  %v1 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 1
  %v2 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 2
  %v3 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 3
  %v4 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 4
  %v5 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 5
  %v6 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 6
  %v7 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 7
  %v8 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 8
  %v9 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 9
  %v10 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 10
  %v11 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 11
  %v12 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 12
  %v13 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 13
  call void asm sideeffect "! use", "{l0},{l1},{l2},{l3},{l4},{l5},{l6},{l7},{i0},{i1},{i2},{i3},{i4},{i5}"(i64 %v0, i64 %v1, i64 %v2, i64 %v3, i64 %v4, i64 %v5, i64 %v6, i64 %v7, i64 %v8, i64 %v9, i64 %v10, i64 %v11, i64 %v12, i64 %v13)
  ret void
}

define void @other_values(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: other_values:
; CHECK:       ! set
; CHECK-DAG:   stx %g1, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %g2, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %g3, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %g4, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %g5, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %o0, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %o1, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %o2, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %o3, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %o4, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %o5, [%fp+{{[0-9]+}}]
; CHECK-DAG:   stx %o7, [%fp+{{[0-9]+}}]
; CHECK:       .Lfiber_pc1:
; CHECK:       .Lfiber_resume1:
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %g1
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %g2
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %g3
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %g4
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %g5
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %o0
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %o1
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %o2
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %o3
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %o4
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %o5
; CHECK-DAG:   ldx [%fp+{{[0-9]+}}], %o7
; CHECK:       ! use
  %v = call { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } asm sideeffect "! set", "={g1},={g2},={g3},={g4},={g5},={o0},={o1},={o2},={o3},={o4},={o5},={o7}"()
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v0 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 0
  %v1 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 1
  %v2 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 2
  %v3 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 3
  %v4 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 4
  %v5 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 5
  %v6 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 6
  %v7 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 7
  %v8 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 8
  %v9 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 9
  %v10 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 10
  %v11 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 11
  call void asm sideeffect "! use", "{g1},{g2},{g3},{g4},{g5},{o0},{o1},{o2},{o3},{o4},{o5},{o7}"(i64 %v0, i64 %v1, i64 %v2, i64 %v3, i64 %v4, i64 %v5, i64 %v6, i64 %v7, i64 %v8, i64 %v9, i64 %v10, i64 %v11)
  ret void
}

define void @double_values(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: double_values:
; CHECK:       ! set
; CHECK-DAG:   std %f0, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f2, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f4, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f6, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f8, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f10, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f12, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f14, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f16, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f18, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f20, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f22, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f24, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f26, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f28, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f30, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f32, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f34, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f36, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f38, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f40, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f42, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f44, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f46, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f48, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f50, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f52, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f54, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f56, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f58, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f60, [%fp+{{[0-9]+}}]
; CHECK-DAG:   std %f62, [%fp+{{[0-9]+}}]
; CHECK:       .Lfiber_pc2:
; CHECK:       .Lfiber_resume2:
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f0
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f2
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f4
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f6
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f8
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f10
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f12
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f14
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f16
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f18
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f20
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f22
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f24
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f26
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f28
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f30
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f32
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f34
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f36
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f38
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f40
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f42
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f44
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f46
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f48
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f50
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f52
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f54
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f56
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f58
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f60
; CHECK-DAG:   ldd [%fp+{{[0-9]+}}], %f62
; CHECK:       ! use
  %v = call { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } asm sideeffect "! set", "={f0},={f2},={f4},={f6},={f8},={f10},={f12},={f14},={f16},={f18},={f20},={f22},={f24},={f26},={f28},={f30},={f32},={f34},={f36},={f38},={f40},={f42},={f44},={f46},={f48},={f50},={f52},={f54},={f56},={f58},={f60},={f62}"()
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v0 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 0
  %v1 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 1
  %v2 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 2
  %v3 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 3
  %v4 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 4
  %v5 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 5
  %v6 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 6
  %v7 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 7
  %v8 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 8
  %v9 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 9
  %v10 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 10
  %v11 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 11
  %v12 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 12
  %v13 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 13
  %v14 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 14
  %v15 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 15
  %v16 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 16
  %v17 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 17
  %v18 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 18
  %v19 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 19
  %v20 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 20
  %v21 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 21
  %v22 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 22
  %v23 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 23
  %v24 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 24
  %v25 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 25
  %v26 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 26
  %v27 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 27
  %v28 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 28
  %v29 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 29
  %v30 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 30
  %v31 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 31
  call void asm sideeffect "! use", "{f0},{f2},{f4},{f6},{f8},{f10},{f12},{f14},{f16},{f18},{f20},{f22},{f24},{f26},{f28},{f30},{f32},{f34},{f36},{f38},{f40},{f42},{f44},{f46},{f48},{f50},{f52},{f54},{f56},{f58},{f60},{f62}"(double %v0, double %v1, double %v2, double %v3, double %v4, double %v5, double %v6, double %v7, double %v8, double %v9, double %v10, double %v11, double %v12, double %v13, double %v14, double %v15, double %v16, double %v17, double %v18, double %v19, double %v20, double %v21, double %v22, double %v23, double %v24, double %v25, double %v26, double %v27, double %v28, double %v29, double %v30, double %v31)
  ret void
}

; Without hardware support for quad precision, a register is stored in two parts.
define fp128 @quad_value(ptr %from, ptr %to, fp128 %a) nounwind {
; CHECK-LABEL: quad_value:
; CHECK-DAG:   std %f4, [%fp+[[HIGH:[0-9]+]]]
; CHECK-DAG:   std %f6, [%fp+[[LOW:[0-9]+]]]
; CHECK:       .Lfiber_resume3:
; CHECK-DAG:   ldd [%fp+[[HIGH]]], %f0
; CHECK-DAG:   ldd [%fp+[[LOW]]], %f2
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  ret fp128 %a
}

; The condition codes have to be computed again.
define i64 @conditions(ptr %from, ptr %to, i64 %a, i64 %b, double %c, double %d, i64 %x, i64 %y) nounwind {
; CHECK-LABEL: conditions:
; CHECK:       .Lfiber_resume4:
; CHECK:       fcmpd %fcc{{[0-3]}}
; CHECK:       cmp
; CHECK:       ret
  %less = icmp slt i64 %a, %b
  %fless = fcmp olt double %c, %d
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %s = select i1 %fless, i64 %x, i64 %y
  %t = select i1 %less, i64 %s, i64 7
  ret i64 %t
}
