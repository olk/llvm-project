; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z13 -O2 -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z13 -O2 -relocation-model=pic -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z13 -O2 -mattr=+backchain -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=s390x-linux-gnu -mcpu=z13 -O2 -mattr=+packed-stack -verify-machineinstrs | FileCheck %s

; A switch preserves only r11, r12, r13 and r15. Values that are live across it
; are kept in the preserved registers or on the stack, and the callee-saved
; integer, floating-point and vector registers are clobbered.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @use(ptr, ptr)

define i64 @integers(ptr %from, ptr %to, i64 %a, i64 %b, i64 %c, i64 %d, i64 %e, i64 %f, i64 %g, i64 %h) nounwind {
; CHECK-LABEL: integers:
; CHECK:       lg %r12, {{[0-9]+}}(%r15)
; CHECK:       lg %r13, {{[0-9]+}}(%r15)
; CHECK:       lgr %r11, %r4
; CHECK:       stg %r6, {{[0-9]+}}(%r15)
; CHECK:       stg %r5, {{[0-9]+}}(%r15)
; CHECK:       larl %r1, .Lfiber_resume0
; CHECK:       br %r5
; CHECK:       .Lfiber_resume0:
; CHECK:       lg %r0, {{[0-9]+}}(%r15)
; CHECK:       msg %r0, {{[0-9]+}}(%r15)
; CHECK:       msg %r11, {{[0-9]+}}(%r15)
; CHECK:       msg %r13, {{[0-9]+}}(%r15)
; CHECK:       msg %r12, {{[0-9]+}}(%r15)
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %ab = mul i64 %a, %b
  %cd = mul i64 %c, %d
  %ef = mul i64 %e, %f
  %gh = mul i64 %g, %h
  %s1 = add i64 %ab, %cd
  %s2 = add i64 %s1, %ef
  %s3 = add i64 %s2, %gh
  ret i64 %s3
}

define double @floats(ptr %from, ptr %to, double %a, double %b, double %c, double %d, double %e, double %f) nounwind {
; CHECK-LABEL: floats:
; CHECK-DAG:   std %f6, {{[0-9]+}}(%r15)
; CHECK-DAG:   std %f4, {{[0-9]+}}(%r15)
; CHECK-DAG:   std %f2, {{[0-9]+}}(%r15)
; CHECK-DAG:   std %f0, {{[0-9]+}}(%r15)
; CHECK:       larl %r1, .Lfiber_resume1
; CHECK:       br %r5
; CHECK-NEXT:  .Lfiber_resume1:
; CHECK-NEXT:  ld %f0, {{[0-9]+}}(%r15)
; CHECK-NEXT:  adb %f0, {{[0-9]+}}(%r15)
; CHECK-NEXT:  ld %f1, {{[0-9]+}}(%r15)
; CHECK-NEXT:  adb %f1, {{[0-9]+}}(%r15)
; CHECK-NEXT:  ld %f2, {{[0-9]+}}(%r15)
; CHECK-NEXT:  adb %f2, {{[0-9]+}}(%r15)
; CHECK-NEXT:  adbr %f0, %f1
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %r1 = fadd double %a, %b
  %r2 = fadd double %c, %d
  %r3 = fadd double %e, %f
  %r4 = fadd double %r1, %r2
  %r5 = fadd double %r4, %r3
  ret double %r5
}

define <4 x i32> @vectors(ptr %from, ptr %to, <4 x i32> %a, <4 x i32> %b, <4 x i32> %c) nounwind {
; CHECK-LABEL: vectors:
; CHECK-DAG:   vst %v24, {{[0-9]+}}(%r15), 3
; CHECK-DAG:   vst %v26, {{[0-9]+}}(%r15), 3
; CHECK-DAG:   vst %v28, {{[0-9]+}}(%r15), 3
; CHECK:       larl %r1, .Lfiber_resume2
; CHECK:       br %r5
; CHECK-NEXT:  .Lfiber_resume2:
; CHECK-NEXT:  vl %v0, {{[0-9]+}}(%r15), 3
; CHECK-NEXT:  vl %v1, {{[0-9]+}}(%r15), 3
; CHECK-NEXT:  vaf %v0, %v1, %v0
; CHECK-NEXT:  vl %v1, {{[0-9]+}}(%r15), 3
; CHECK:       vaf %v24, %v0, %v1
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %r1 = add <4 x i32> %a, %b
  %r2 = add <4 x i32> %r1, %c
  ret <4 x i32> %r2
}

define i64 @r6_r10(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: r6_r10:
; CHECK:       #APP
; CHECK-NEXT:  lghi %r6, 6
; CHECK-NEXT:  #NO_APP
; CHECK:       stg %r6, {{[0-9]+}}(%r15)
; CHECK:       #APP
; CHECK-NEXT:  lghi %r7, 7
; CHECK-NEXT:  #NO_APP
; CHECK:       stg %r7, {{[0-9]+}}(%r15)
; CHECK:       #APP
; CHECK-NEXT:  lghi %r8, 8
; CHECK-NEXT:  #NO_APP
; CHECK:       #APP
; CHECK-NEXT:  lghi %r9, 9
; CHECK-NEXT:  #NO_APP
; CHECK:       #APP
; CHECK-NEXT:  lghi %r10, 10
; CHECK-NEXT:  #NO_APP
; CHECK:       lgr %r11, %r8
; CHECK:       lgr %r13, %r9
; CHECK:       lgr %r12, %r10
; CHECK:       larl %r1, .Lfiber_resume3
; CHECK:       br %r5
; CHECK-NEXT:  .Lfiber_resume3:
; CHECK-NEXT:  lg %r6, {{[0-9]+}}(%r15)
; CHECK-NEXT:  lg %r7, {{[0-9]+}}(%r15)
; CHECK-NEXT:  lgr %r8, %r11
; CHECK-NEXT:  lgr %r9, %r13
; CHECK-NEXT:  lgr %r10, %r12
; CHECK-NEXT:  #APP
; CHECK-NEXT:  agr %r2, %r6
; CHECK-NEXT:  agr %r2, %r7
; CHECK-NEXT:  agr %r2, %r8
; CHECK-NEXT:  agr %r2, %r9
; CHECK-NEXT:  agr %r2, %r10
  %a6 = call i64 asm sideeffect "lghi 6, 6", "={r6}"()
  %a7 = call i64 asm sideeffect "lghi 7, 7", "={r7}"()
  %a8 = call i64 asm sideeffect "lghi 8, 8", "={r8}"()
  %a9 = call i64 asm sideeffect "lghi 9, 9", "={r9}"()
  %a10 = call i64 asm sideeffect "lghi 10, 10", "={r10}"()
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %s = call i64 asm sideeffect "agr $0, $1; agr $0, $2; agr $0, $3; agr $0, $4; agr $0, $5", "=r,{r6},{r7},{r8},{r9},{r10}"(i64 %a6, i64 %a7, i64 %a8, i64 %a9, i64 %a10)
  ret i64 %s
}

define double @f8_f15(ptr %from, ptr %to, ptr %p) nounwind {
; CHECK-LABEL: f8_f15:
; CHECK:       #APP
; CHECK-NEXT:  ld %f8, 0(%r4)
; CHECK-NEXT:  #NO_APP
; CHECK-NEXT:  std %f8, {{[0-9]+}}(%r15)
; CHECK-DAG:   std %f9, {{[0-9]+}}(%r15)
; CHECK-DAG:   std %f10, {{[0-9]+}}(%r15)
; CHECK-DAG:   std %f11, {{[0-9]+}}(%r15)
; CHECK-DAG:   std %f12, {{[0-9]+}}(%r15)
; CHECK-DAG:   std %f13, {{[0-9]+}}(%r15)
; CHECK-DAG:   std %f14, {{[0-9]+}}(%r15)
; CHECK-DAG:   std %f15, {{[0-9]+}}(%r15)
; CHECK:       larl %r1, .Lfiber_resume4
; CHECK:       br %r5
; CHECK-NEXT:  .Lfiber_resume4:
; CHECK-NEXT:  ld %f8, {{[0-9]+}}(%r15)
; CHECK-NEXT:  ld %f9, {{[0-9]+}}(%r15)
; CHECK-NEXT:  ld %f10, {{[0-9]+}}(%r15)
; CHECK-NEXT:  ld %f11, {{[0-9]+}}(%r15)
; CHECK-NEXT:  ld %f12, {{[0-9]+}}(%r15)
; CHECK-NEXT:  ld %f13, {{[0-9]+}}(%r15)
; CHECK-NEXT:  ld %f14, {{[0-9]+}}(%r15)
; CHECK-NEXT:  ld %f15, {{[0-9]+}}(%r15)
; CHECK-NEXT:  #APP
; CHECK-NEXT:  adbr %f0, %f8
; CHECK-NEXT:  adbr %f0, %f9
; CHECK-NEXT:  adbr %f0, %f10
; CHECK-NEXT:  adbr %f0, %f11
; CHECK-NEXT:  adbr %f0, %f12
; CHECK-NEXT:  adbr %f0, %f13
; CHECK-NEXT:  adbr %f0, %f14
; CHECK-NEXT:  adbr %f0, %f15
  %d8 = call double asm sideeffect "ld $0, 0($1)", "={f8},r"(ptr %p)
  %d9 = call double asm sideeffect "ld $0, 0($1)", "={f9},r"(ptr %p)
  %d10 = call double asm sideeffect "ld $0, 0($1)", "={f10},r"(ptr %p)
  %d11 = call double asm sideeffect "ld $0, 0($1)", "={f11},r"(ptr %p)
  %d12 = call double asm sideeffect "ld $0, 0($1)", "={f12},r"(ptr %p)
  %d13 = call double asm sideeffect "ld $0, 0($1)", "={f13},r"(ptr %p)
  %d14 = call double asm sideeffect "ld $0, 0($1)", "={f14},r"(ptr %p)
  %d15 = call double asm sideeffect "ld $0, 0($1)", "={f15},r"(ptr %p)
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  %s = call double asm sideeffect "adbr $0, $1; adbr $0, $2; adbr $0, $3; adbr $0, $4; adbr $0, $5; adbr $0, $6; adbr $0, $7; adbr $0, $8", "={f0},{f8},{f9},{f10},{f11},{f12},{f13},{f14},{f15}"(double %d8, double %d9, double %d10, double %d11, double %d12, double %d13, double %d14, double %d15)
  ret double %s
}

define void @base_pointer(i32 %n, ptr %to) nounwind {
; CHECK-LABEL: base_pointer:
; CHECK:       lgr %r11, %r15
; CHECK:       la %r3, {{[0-9]+}}(%r11)
; CHECK:       la %r4, {{[0-9]+}}(%r11)
; CHECK:       larl %r1, .Lfiber_resume5
; CHECK:       stg %r11, 8(%r4)
; CHECK:       stg %r12, 24(%r4)
; CHECK:       stg %r13, 32(%r4)
; CHECK:       br %r5
; CHECK-NEXT:  .Lfiber_resume5:
; CHECK-NEXT:  lgr %r2, %r13
; CHECK-NEXT:  lgr %r3, %r12
; CHECK-NEXT:  brasl %r14, use@PLT
; CHECK-NEXT:  ld %f8, {{[0-9]+}}(%r11)
; CHECK:       lmg %r6, %r15, {{[0-9]+}}(%r11)
  %vla = alloca i32, i32 %n, align 16
  %buf = alloca [128 x i8], align 64
  call void @use(ptr %buf, ptr %vla)
  %from = alloca [6 x ptr], align 8
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  call void @use(ptr %buf, ptr %vla)
  ret void
}
