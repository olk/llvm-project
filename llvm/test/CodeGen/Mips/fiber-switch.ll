; RUN: llc < %s -mtriple=mipsel-linux-gnu -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mipsel-linux-gnu -O0 -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mipsel-linux-gnu -relocation-model=pic -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mips-linux-gnu -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mips-linux-gnu -mcpu=mips2 -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mips-linux-gnu -mcpu=mips64r2 -target-abi=o32 -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mipsel-linux-musl -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mips-elf -mattr=+noabicalls -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mips-linux-gnu -mcpu=mips1 -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mipsel-linux-gnu -mcpu=mips32r6 -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R6,JR
; RUN: llc < %s -mtriple=mips-linux-gnu -mcpu=mips32r6 -relocation-model=pic -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R6,JR
; RUN: llc < %s -mtriple=mipsel-linux-gnu -mcpu=mips32r2 -mattr=+use-indirect-jump-hazard -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R1,HB
; RUN: llc < %s -mtriple=mipsel-linux-gnu -mcpu=mips32r6 -mattr=+use-indirect-jump-hazard -verify-machineinstrs | FileCheck %s -DST=sw -DLD=lw '-D#W=4' --check-prefixes=CHECK,R6,HB
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 -verify-machineinstrs | FileCheck %s -DST=sd -DLD=ld '-D#W=8' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 -O0 -verify-machineinstrs | FileCheck %s -DST=sd -DLD=ld '-D#W=8' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 -relocation-model=pic -verify-machineinstrs | FileCheck %s -DST=sd -DLD=ld '-D#W=8' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mips64-linux-gnuabi64 -verify-machineinstrs | FileCheck %s -DST=sd -DLD=ld '-D#W=8' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mips64-linux-gnuabi64 -mcpu=mips3 -verify-machineinstrs | FileCheck %s -DST=sd -DLD=ld '-D#W=8' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mips64-unknown-freebsd -verify-machineinstrs | FileCheck %s -DST=sd -DLD=ld '-D#W=8' --check-prefixes=CHECK,R1,JR
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 -mcpu=mips64r6 -verify-machineinstrs | FileCheck %s -DST=sd -DLD=ld '-D#W=8' --check-prefixes=CHECK,R6,JR
; RUN: llc < %s -mtriple=mips64-linux-gnuabi64 -mcpu=mips64r6 -relocation-model=pic -verify-machineinstrs | FileCheck %s -DST=sd -DLD=ld '-D#W=8' --check-prefixes=CHECK,R6,JR
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 -mcpu=mips64r2 -mattr=+use-indirect-jump-hazard -verify-machineinstrs | FileCheck %s -DST=sd -DLD=ld '-D#W=8' --check-prefixes=CHECK,R1,HB
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 -mcpu=mips64r6 -mattr=+use-indirect-jump-hazard -verify-machineinstrs | FileCheck %s -DST=sd -DLD=ld '-D#W=8' --check-prefixes=CHECK,R6,HB
; RUN: llc < %s -mtriple=mipsel-linux-gnu -filetype=obj | llvm-objdump -d --no-show-raw-insn - | FileCheck %s --check-prefixes=OBJ,OBJ-R1
; RUN: llc < %s -mtriple=mips64-linux-gnuabi64 -filetype=obj | llvm-objdump -d --no-show-raw-insn - | FileCheck %s --check-prefixes=OBJ,OBJ-R1
; RUN: llc < %s -mtriple=mips-linux-gnu -mcpu=mips32r6 -filetype=obj | llvm-objdump -d --no-show-raw-insn - | FileCheck %s --check-prefixes=OBJ,OBJ-R6
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 -mcpu=mips64r6 -filetype=obj | llvm-objdump -d --no-show-raw-insn - | FileCheck %s --check-prefixes=OBJ,OBJ-R6

; The state of the fiber to resume is in $4, the value and the result are in $5,
; and the state of this fiber is in $6. The code that resumes a fiber loads $28,
; $29 and $30 for it, and jumps to the address in $25, because a function expects
; its address there. The fiber itself loads $23 from its state, whose address is
; in $4 then.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

; The function saves $ra for its caller, although it does not call a function.
define ptr @switch(ptr %from, ptr %to, ptr %value) nounwind {
; CHECK-LABEL: switch:
; CHECK:       [[ST]] $ra, [[RA:[0-9]+]]($sp)
; R1:          bal [[PC:.*fiber_pc0]]
; R1-NEXT:     nop
; R1-NEXT:     [[PC]]:
; R1-NEXT:     {{d?}}addiu $12, $ra, %lo([[RESUME:.*fiber_resume0]]-[[PC]])
; R6:          lapc $12, [[RESUME:.*fiber_resume0]]
; CHECK-NEXT:  [[ST]] $sp, 0($6)
; CHECK-NEXT:  [[ST]] $fp, [[#W]]($6)
; CHECK-NEXT:  [[ST]] $12, [[#mul(W,2)]]($6)
; CHECK-NEXT:  [[ST]] $gp, [[#mul(W,3)]]($6)
; CHECK-NEXT:  [[ST]] $23, [[#mul(W,4)]]($6)
; CHECK-NEXT:  [[LD]] $25, [[#mul(W,2)]]($4)
; CHECK-NEXT:  [[LD]] $fp, [[#W]]($4)
; CHECK-NEXT:  [[LD]] $gp, [[#mul(W,3)]]($4)
; CHECK-NEXT:  [[LD]] $sp, 0($4)
; JR-NEXT:     jr $25
; HB-NEXT:     jr.hb $25
; CHECK-NEXT:  move $ra, $zero
; CHECK-NEXT:  [[RESUME]]:
; CHECK-NEXT:  [[LD]] $23, [[#mul(W,4)]]($4)
; CHECK:       move $2, $5
; CHECK:       [[LD]] $ra, [[RA]]($sp)
; CHECK:       jr $ra
;
; OBJ-LABEL:   <switch>:
; OBJ-R1:      bal 0x[[#%x,PC:]]
; OBJ-R1-NEXT: nop
; OBJ-R1-NEXT: [[#%x,PC]]:{{.*}}addiu $12, $ra, 0x30
; OBJ-R6:      [[#%x,PC:]]: lapc $12, 0x30
; OBJ:         [[#%x,PC+40]]: jr $25
; OBJ-NEXT:    [[#%x,PC+44]]: move $ra, $zero
; OBJ-NEXT:    [[#%x,PC+48]]: l{{[wd]}} $23, 0x{{[12]}}0($4)
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

; Nothing is saved for a caller.
define void @jump(ptr %to, ptr %value) nounwind {
; CHECK-LABEL: jump:
; CHECK-NOT:   [[ST]] ${{[1-9]}}
; CHECK-NOT:   fiber_pc
; CHECK:       [[LD]] $25, [[#mul(W,2)]]($4)
; CHECK-NEXT:  [[LD]] $fp, [[#W]]($4)
; CHECK-NEXT:  [[LD]] $gp, [[#mul(W,3)]]($4)
; CHECK-NEXT:  [[LD]] $sp, 0($4)
; JR-NEXT:     jr $25
; HB-NEXT:     jr.hb $25
; CHECK-NEXT:  move $ra, $zero
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}
