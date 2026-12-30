; RUN: llc < %s -mtriple=mipsel-linux-gnu -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,O32,O32-DOUBLE
; RUN: llc < %s -mtriple=mips-linux-gnu -mattr=+fpxx -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,O32,O32-DOUBLE
; RUN: llc < %s -mtriple=mips-linux-gnu -mcpu=mips32r2 -mattr=+fp64 -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,O32,O32-DOUBLE
; RUN: llc < %s -mtriple=mipsel-linux-gnu -mcpu=mips32r6 -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,O32,O32-DOUBLE
; RUN: llc < %s -mtriple=mipsel-linux-gnu -mcpu=mips64r2 -target-abi=o32 -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,O32,O32-DOUBLE
; RUN: llc < %s -mtriple=mipsel-linux-gnu -mattr=+single-float -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,O32,O32-SINGLE
; RUN: llc < %s -mtriple=mipsel-linux-gnu -mattr=+soft-float -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,O32
; RUN: llc < %s -mtriple=mipsel-linux-gnu -mcpu=mips32r6 -mattr=+soft-float -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,O32
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,N64,N64-DOUBLE
; RUN: llc < %s -mtriple=mips64-linux-gnuabi64 -mcpu=mips64r6 -relocation-model=pic -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,N64,N64-DOUBLE
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 -mattr=+single-float -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,N64,N64-SINGLE
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 -mattr=+soft-float -verify-machineinstrs | FileCheck %s --check-prefixes=CHECK,N64

; A switch preserves only $23, $28, $29 and $30. The other registers that a call
; preserves have to be saved for the caller of the function, and values in them
; have to be loaded again behind the switch. Soft-float code does not save
; floating-point registers.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)

define void @callee_saved(ptr %from, ptr %to) nounwind {
; CHECK-LABEL:        callee_saved:
; CHECK:              {{d?}}addiu $sp, $sp, -{{[0-9]+}}
; O32-DOUBLE-NEXT:    sdc1 $f30, {{[0-9]+}}($sp)
; O32-DOUBLE-NEXT:    sdc1 $f28, {{[0-9]+}}($sp)
; O32-DOUBLE-NEXT:    sdc1 $f26, {{[0-9]+}}($sp)
; O32-DOUBLE-NEXT:    sdc1 $f24, {{[0-9]+}}($sp)
; O32-DOUBLE-NEXT:    sdc1 $f22, {{[0-9]+}}($sp)
; O32-DOUBLE-NEXT:    sdc1 $f20, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    swc1 $f31, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    swc1 $f30, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    swc1 $f29, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    swc1 $f28, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    swc1 $f27, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    swc1 $f26, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    swc1 $f25, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    swc1 $f24, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    swc1 $f23, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    swc1 $f22, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    swc1 $f21, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    swc1 $f20, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    sdc1 $f31, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    sdc1 $f30, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    sdc1 $f29, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    sdc1 $f28, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    sdc1 $f27, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    sdc1 $f26, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    sdc1 $f25, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    sdc1 $f24, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    swc1 $f31, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    swc1 $f30, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    swc1 $f29, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    swc1 $f28, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    swc1 $f27, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    swc1 $f26, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    swc1 $f25, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    swc1 $f24, {{[0-9]+}}($sp)
; O32-NEXT:           sw $ra, {{[0-9]+}}($sp)
; O32-NEXT:           sw $22, {{[0-9]+}}($sp)
; O32-NEXT:           sw $21, {{[0-9]+}}($sp)
; O32-NEXT:           sw $20, {{[0-9]+}}($sp)
; O32-NEXT:           sw $19, {{[0-9]+}}($sp)
; O32-NEXT:           sw $18, {{[0-9]+}}($sp)
; O32-NEXT:           sw $17, {{[0-9]+}}($sp)
; O32-NEXT:           sw $16, {{[0-9]+}}($sp)
; N64-NEXT:           sd $ra, {{[0-9]+}}($sp)
; N64-NEXT:           sd $22, {{[0-9]+}}($sp)
; N64-NEXT:           sd $21, {{[0-9]+}}($sp)
; N64-NEXT:           sd $20, {{[0-9]+}}($sp)
; N64-NEXT:           sd $19, {{[0-9]+}}($sp)
; N64-NEXT:           sd $18, {{[0-9]+}}($sp)
; N64-NEXT:           sd $17, {{[0-9]+}}($sp)
; N64-NEXT:           sd $16, {{[0-9]+}}($sp)
; CHECK-NEXT:         move
; CHECK:              fiber_resume0:
; CHECK-NEXT:         l{{[dw]}} $23, {{16|32}}($4)
; O32-NEXT:           lw $16, {{[0-9]+}}($sp)
; O32-NEXT:           lw $17, {{[0-9]+}}($sp)
; O32-NEXT:           lw $18, {{[0-9]+}}($sp)
; O32-NEXT:           lw $19, {{[0-9]+}}($sp)
; O32-NEXT:           lw $20, {{[0-9]+}}($sp)
; O32-NEXT:           lw $21, {{[0-9]+}}($sp)
; O32-NEXT:           lw $22, {{[0-9]+}}($sp)
; O32-NEXT:           lw $ra, {{[0-9]+}}($sp)
; N64-NEXT:           ld $16, {{[0-9]+}}($sp)
; N64-NEXT:           ld $17, {{[0-9]+}}($sp)
; N64-NEXT:           ld $18, {{[0-9]+}}($sp)
; N64-NEXT:           ld $19, {{[0-9]+}}($sp)
; N64-NEXT:           ld $20, {{[0-9]+}}($sp)
; N64-NEXT:           ld $21, {{[0-9]+}}($sp)
; N64-NEXT:           ld $22, {{[0-9]+}}($sp)
; N64-NEXT:           ld $ra, {{[0-9]+}}($sp)
; O32-DOUBLE-NEXT:    ldc1 $f20, {{[0-9]+}}($sp)
; O32-DOUBLE-NEXT:    ldc1 $f22, {{[0-9]+}}($sp)
; O32-DOUBLE-NEXT:    ldc1 $f24, {{[0-9]+}}($sp)
; O32-DOUBLE-NEXT:    ldc1 $f26, {{[0-9]+}}($sp)
; O32-DOUBLE-NEXT:    ldc1 $f28, {{[0-9]+}}($sp)
; O32-DOUBLE-NEXT:    ldc1 $f30, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    lwc1 $f20, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    lwc1 $f21, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    lwc1 $f22, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    lwc1 $f23, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    lwc1 $f24, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    lwc1 $f25, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    lwc1 $f26, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    lwc1 $f27, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    lwc1 $f28, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    lwc1 $f29, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    lwc1 $f30, {{[0-9]+}}($sp)
; O32-SINGLE-NEXT:    lwc1 $f31, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    ldc1 $f24, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    ldc1 $f25, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    ldc1 $f26, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    ldc1 $f27, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    ldc1 $f28, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    ldc1 $f29, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    ldc1 $f30, {{[0-9]+}}($sp)
; N64-DOUBLE-NEXT:    ldc1 $f31, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    lwc1 $f24, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    lwc1 $f25, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    lwc1 $f26, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    lwc1 $f27, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    lwc1 $f28, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    lwc1 $f29, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    lwc1 $f30, {{[0-9]+}}($sp)
; N64-SINGLE-NEXT:    lwc1 $f31, {{[0-9]+}}($sp)
; CHECK-NEXT:         jr $ra
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  ret void
}

; $23 and $fp keep their values. One of the others can be in $gp.
define void @values(ptr %from, ptr %to) nounwind {
; CHECK-LABEL:        values:
; CHECK:              # set
; CHECK-DAG:          {{s[dw] \$16, [0-9]+\(\$sp\)|move \$gp, \$16$}}
; CHECK-DAG:          {{s[dw] \$17, [0-9]+\(\$sp\)|move \$gp, \$17$}}
; CHECK-DAG:          {{s[dw] \$18, [0-9]+\(\$sp\)|move \$gp, \$18$}}
; CHECK-DAG:          {{s[dw] \$19, [0-9]+\(\$sp\)|move \$gp, \$19$}}
; CHECK-DAG:          {{s[dw] \$20, [0-9]+\(\$sp\)|move \$gp, \$20$}}
; CHECK-DAG:          {{s[dw] \$21, [0-9]+\(\$sp\)|move \$gp, \$21$}}
; CHECK-DAG:          {{s[dw] \$22, [0-9]+\(\$sp\)|move \$gp, \$22$}}
; CHECK:              fiber_resume1:
; CHECK-NEXT:         l{{[dw]}} $23, {{16|32}}($4)
; CHECK-DAG:          {{l[dw] \$16, [0-9]+\(\$sp\)|move \$16, \$gp$}}
; CHECK-DAG:          {{l[dw] \$17, [0-9]+\(\$sp\)|move \$17, \$gp$}}
; CHECK-DAG:          {{l[dw] \$18, [0-9]+\(\$sp\)|move \$18, \$gp$}}
; CHECK-DAG:          {{l[dw] \$19, [0-9]+\(\$sp\)|move \$19, \$gp$}}
; CHECK-DAG:          {{l[dw] \$20, [0-9]+\(\$sp\)|move \$20, \$gp$}}
; CHECK-DAG:          {{l[dw] \$21, [0-9]+\(\$sp\)|move \$21, \$gp$}}
; CHECK-DAG:          {{l[dw] \$22, [0-9]+\(\$sp\)|move \$22, \$gp$}}
; CHECK:              # use
  %v = call { ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr } asm sideeffect "# set", "={$16},={$17},={$18},={$19},={$20},={$21},={$22},={$23},={$30}"()
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %v0 = extractvalue { ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr } %v, 0
  %v1 = extractvalue { ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr } %v, 1
  %v2 = extractvalue { ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr } %v, 2
  %v3 = extractvalue { ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr } %v, 3
  %v4 = extractvalue { ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr } %v, 4
  %v5 = extractvalue { ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr } %v, 5
  %v6 = extractvalue { ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr } %v, 6
  %v7 = extractvalue { ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr } %v, 7
  %v8 = extractvalue { ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr, ptr } %v, 8
  call void asm sideeffect "# use", "{$16},{$17},{$18},{$19},{$20},{$21},{$22},{$23},{$30}"(ptr %v0, ptr %v1, ptr %v2, ptr %v3, ptr %v4, ptr %v5, ptr %v6, ptr %v7, ptr %v8)
  ret void
}
