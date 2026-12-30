; RUN: split-file %s %t
; RUN: llc < %t/o32-double.ll -mtriple=mipsel-linux-gnu -verify-machineinstrs | FileCheck %t/o32-double.ll
; RUN: llc < %t/o32-double.ll -mtriple=mipsel-linux-gnu -O0 -verify-machineinstrs | FileCheck %t/o32-double.ll
; RUN: llc < %t/o32-double.ll -mtriple=mips-linux-gnu -mattr=+fpxx -verify-machineinstrs | FileCheck %t/o32-double.ll
; RUN: llc < %t/o32-double.ll -mtriple=mips-linux-gnu -mcpu=mips32r2 -mattr=+fp64 -verify-machineinstrs | FileCheck %t/o32-double.ll
; RUN: llc < %t/o32-double.ll -mtriple=mipsel-linux-gnu -mcpu=mips32r6 -verify-machineinstrs | FileCheck %t/o32-double.ll
; RUN: llc < %t/o32-single.ll -mtriple=mipsel-linux-gnu -mattr=+single-float -verify-machineinstrs | FileCheck %t/o32-single.ll
; RUN: llc < %t/n64-double.ll -mtriple=mips64el-linux-gnuabi64 -verify-machineinstrs | FileCheck %t/n64-double.ll
; RUN: llc < %t/n64-double.ll -mtriple=mips64-linux-gnuabi64 -mcpu=mips64r6 -verify-machineinstrs | FileCheck %t/n64-double.ll
; RUN: llc < %t/msa.ll -mtriple=mipsel-linux-gnu -mcpu=p5600 -mattr=+fp64,+msa -verify-machineinstrs | FileCheck %t/msa.ll
; RUN: llc < %t/msa.ll -mtriple=mips64el-linux-gnuabi64 -mcpu=mips64r6 -mattr=+msa -verify-machineinstrs | FileCheck %t/msa.ll

; A switch changes all floating-point and vector registers, also those that a
; call preserves.

;--- o32-double.ll
declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define void @double_values(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: double_values:
; CHECK:       # set
; CHECK-DAG:   sdc1 $f20, {{[0-9]+}}($sp)
; CHECK-DAG:   sdc1 $f22, {{[0-9]+}}($sp)
; CHECK-DAG:   sdc1 $f24, {{[0-9]+}}($sp)
; CHECK-DAG:   sdc1 $f26, {{[0-9]+}}($sp)
; CHECK-DAG:   sdc1 $f28, {{[0-9]+}}($sp)
; CHECK-DAG:   sdc1 $f30, {{[0-9]+}}($sp)
; CHECK:       {{fiber_pc0:|lapc}}
; CHECK:       fiber_resume0:
; CHECK-DAG:   ldc1 $f20, {{[0-9]+}}($sp)
; CHECK-DAG:   ldc1 $f22, {{[0-9]+}}($sp)
; CHECK-DAG:   ldc1 $f24, {{[0-9]+}}($sp)
; CHECK-DAG:   ldc1 $f26, {{[0-9]+}}($sp)
; CHECK-DAG:   ldc1 $f28, {{[0-9]+}}($sp)
; CHECK-DAG:   ldc1 $f30, {{[0-9]+}}($sp)
; CHECK:       # use
  %v = call { double, double, double, double, double, double } asm sideeffect "# set", "={$f20},={$f22},={$f24},={$f26},={$f28},={$f30}"()
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v0 = extractvalue { double, double, double, double, double, double } %v, 0
  %v1 = extractvalue { double, double, double, double, double, double } %v, 1
  %v2 = extractvalue { double, double, double, double, double, double } %v, 2
  %v3 = extractvalue { double, double, double, double, double, double } %v, 3
  %v4 = extractvalue { double, double, double, double, double, double } %v, 4
  %v5 = extractvalue { double, double, double, double, double, double } %v, 5
  call void asm sideeffect "# use", "{$f20},{$f22},{$f24},{$f26},{$f28},{$f30}"(double %v0, double %v1, double %v2, double %v3, double %v4, double %v5)
  ret void
}

;--- o32-single.ll
declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define void @float_values(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: float_values:
; CHECK:       # set
; CHECK-DAG:   swc1 $f20, {{[0-9]+}}($sp)
; CHECK-DAG:   swc1 $f21, {{[0-9]+}}($sp)
; CHECK-DAG:   swc1 $f22, {{[0-9]+}}($sp)
; CHECK-DAG:   swc1 $f23, {{[0-9]+}}($sp)
; CHECK-DAG:   swc1 $f24, {{[0-9]+}}($sp)
; CHECK-DAG:   swc1 $f25, {{[0-9]+}}($sp)
; CHECK-DAG:   swc1 $f26, {{[0-9]+}}($sp)
; CHECK-DAG:   swc1 $f27, {{[0-9]+}}($sp)
; CHECK-DAG:   swc1 $f28, {{[0-9]+}}($sp)
; CHECK-DAG:   swc1 $f29, {{[0-9]+}}($sp)
; CHECK-DAG:   swc1 $f30, {{[0-9]+}}($sp)
; CHECK-DAG:   swc1 $f31, {{[0-9]+}}($sp)
; CHECK:       {{fiber_pc0:|lapc}}
; CHECK:       fiber_resume0:
; CHECK-DAG:   lwc1 $f20, {{[0-9]+}}($sp)
; CHECK-DAG:   lwc1 $f21, {{[0-9]+}}($sp)
; CHECK-DAG:   lwc1 $f22, {{[0-9]+}}($sp)
; CHECK-DAG:   lwc1 $f23, {{[0-9]+}}($sp)
; CHECK-DAG:   lwc1 $f24, {{[0-9]+}}($sp)
; CHECK-DAG:   lwc1 $f25, {{[0-9]+}}($sp)
; CHECK-DAG:   lwc1 $f26, {{[0-9]+}}($sp)
; CHECK-DAG:   lwc1 $f27, {{[0-9]+}}($sp)
; CHECK-DAG:   lwc1 $f28, {{[0-9]+}}($sp)
; CHECK-DAG:   lwc1 $f29, {{[0-9]+}}($sp)
; CHECK-DAG:   lwc1 $f30, {{[0-9]+}}($sp)
; CHECK-DAG:   lwc1 $f31, {{[0-9]+}}($sp)
; CHECK:       # use
  %v = call { float, float, float, float, float, float, float, float, float, float, float, float } asm sideeffect "# set", "={$f20},={$f21},={$f22},={$f23},={$f24},={$f25},={$f26},={$f27},={$f28},={$f29},={$f30},={$f31}"()
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v0 = extractvalue { float, float, float, float, float, float, float, float, float, float, float, float } %v, 0
  %v1 = extractvalue { float, float, float, float, float, float, float, float, float, float, float, float } %v, 1
  %v2 = extractvalue { float, float, float, float, float, float, float, float, float, float, float, float } %v, 2
  %v3 = extractvalue { float, float, float, float, float, float, float, float, float, float, float, float } %v, 3
  %v4 = extractvalue { float, float, float, float, float, float, float, float, float, float, float, float } %v, 4
  %v5 = extractvalue { float, float, float, float, float, float, float, float, float, float, float, float } %v, 5
  %v6 = extractvalue { float, float, float, float, float, float, float, float, float, float, float, float } %v, 6
  %v7 = extractvalue { float, float, float, float, float, float, float, float, float, float, float, float } %v, 7
  %v8 = extractvalue { float, float, float, float, float, float, float, float, float, float, float, float } %v, 8
  %v9 = extractvalue { float, float, float, float, float, float, float, float, float, float, float, float } %v, 9
  %v10 = extractvalue { float, float, float, float, float, float, float, float, float, float, float, float } %v, 10
  %v11 = extractvalue { float, float, float, float, float, float, float, float, float, float, float, float } %v, 11
  call void asm sideeffect "# use", "{$f20},{$f21},{$f22},{$f23},{$f24},{$f25},{$f26},{$f27},{$f28},{$f29},{$f30},{$f31}"(float %v0, float %v1, float %v2, float %v3, float %v4, float %v5, float %v6, float %v7, float %v8, float %v9, float %v10, float %v11)
  ret void
}

;--- n64-double.ll
declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define void @double_values(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: double_values:
; CHECK:       # set
; CHECK-DAG:   sdc1 $f24, {{[0-9]+}}($sp)
; CHECK-DAG:   sdc1 $f25, {{[0-9]+}}($sp)
; CHECK-DAG:   sdc1 $f26, {{[0-9]+}}($sp)
; CHECK-DAG:   sdc1 $f27, {{[0-9]+}}($sp)
; CHECK-DAG:   sdc1 $f28, {{[0-9]+}}($sp)
; CHECK-DAG:   sdc1 $f29, {{[0-9]+}}($sp)
; CHECK-DAG:   sdc1 $f30, {{[0-9]+}}($sp)
; CHECK-DAG:   sdc1 $f31, {{[0-9]+}}($sp)
; CHECK:       {{fiber_pc0:|lapc}}
; CHECK:       fiber_resume0:
; CHECK-DAG:   ldc1 $f24, {{[0-9]+}}($sp)
; CHECK-DAG:   ldc1 $f25, {{[0-9]+}}($sp)
; CHECK-DAG:   ldc1 $f26, {{[0-9]+}}($sp)
; CHECK-DAG:   ldc1 $f27, {{[0-9]+}}($sp)
; CHECK-DAG:   ldc1 $f28, {{[0-9]+}}($sp)
; CHECK-DAG:   ldc1 $f29, {{[0-9]+}}($sp)
; CHECK-DAG:   ldc1 $f30, {{[0-9]+}}($sp)
; CHECK-DAG:   ldc1 $f31, {{[0-9]+}}($sp)
; CHECK:       # use
  %v = call { double, double, double, double, double, double, double, double } asm sideeffect "# set", "={$f24},={$f25},={$f26},={$f27},={$f28},={$f29},={$f30},={$f31}"()
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v0 = extractvalue { double, double, double, double, double, double, double, double } %v, 0
  %v1 = extractvalue { double, double, double, double, double, double, double, double } %v, 1
  %v2 = extractvalue { double, double, double, double, double, double, double, double } %v, 2
  %v3 = extractvalue { double, double, double, double, double, double, double, double } %v, 3
  %v4 = extractvalue { double, double, double, double, double, double, double, double } %v, 4
  %v5 = extractvalue { double, double, double, double, double, double, double, double } %v, 5
  %v6 = extractvalue { double, double, double, double, double, double, double, double } %v, 6
  %v7 = extractvalue { double, double, double, double, double, double, double, double } %v, 7
  call void asm sideeffect "# use", "{$f24},{$f25},{$f26},{$f27},{$f28},{$f29},{$f30},{$f31}"(double %v0, double %v1, double %v2, double %v3, double %v4, double %v5, double %v6, double %v7)
  ret void
}

;--- msa.ll
declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define void @vector_values(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: vector_values:
; CHECK:       # set
; CHECK-DAG:   st.w $w24, {{[0-9]+}}($sp)
; CHECK-DAG:   st.w $w26, {{[0-9]+}}($sp)
; CHECK-DAG:   st.w $w28, {{[0-9]+}}($sp)
; CHECK-DAG:   st.w $w30, {{[0-9]+}}($sp)
; CHECK-DAG:   st.w $w31, {{[0-9]+}}($sp)
; CHECK:       {{fiber_pc0:|lapc}}
; CHECK:       fiber_resume0:
; CHECK-DAG:   ld.w $w24, {{[0-9]+}}($sp)
; CHECK-DAG:   ld.w $w26, {{[0-9]+}}($sp)
; CHECK-DAG:   ld.w $w28, {{[0-9]+}}($sp)
; CHECK-DAG:   ld.w $w30, {{[0-9]+}}($sp)
; CHECK-DAG:   ld.w $w31, {{[0-9]+}}($sp)
; CHECK:       # use
  %v = call { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } asm sideeffect "# set", "={$w24},={$w26},={$w28},={$w30},={$w31}"()
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v0 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 0
  %v1 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 1
  %v2 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 2
  %v3 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 3
  %v4 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 4
  call void asm sideeffect "# use", "{$w24},{$w26},{$w28},{$w30},{$w31}"(<4 x i32> %v0, <4 x i32> %v1, <4 x i32> %v2, <4 x i32> %v3, <4 x i32> %v4)
  ret void
}
