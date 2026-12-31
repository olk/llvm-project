; RUN: llc < %s -mtriple=sparc64-linux-gnu -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=sparc64-linux-gnu -filetype=obj -o /dev/null

; A branch on a condition code reaches 1 MiB, and a branch on a register reaches
; 128 KiB. Here this is not enough because of the 52 bytes of a switch and the 28
; bytes of a jump.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define i32 @over_switch(ptr %from, ptr %to, i32 %n) nounwind {
; CHECK-LABEL: over_switch:
; CHECK:       bne %icc, .LBB0_[[SWITCH:[0-9]+]]
; CHECK-NEXT:  nop
; CHECK:       ba .LBB0_[[EXIT:[0-9]+]]
; CHECK-NEXT:  nop
; CHECK:       .LBB0_[[SWITCH]]:
; CHECK:       .Lfiber_resume0:
; CHECK:       .skip 1048508
; CHECK:       .LBB0_[[EXIT]]:
  %c = icmp eq i32 %n, 0
  br i1 %c, label %exit, label %switch

switch:
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  call void asm sideeffect ".space 1048508", ""()
  br label %exit

exit:
  %v = phi i32 [ 1, %0 ], [ 2, %switch ]
  ret i32 %v
}

define i32 @over_jump(ptr %to, i64 %n) nounwind {
; CHECK-LABEL: over_jump:
; CHECK:       brnz %i1, .LBB1_[[JUMP:[0-9]+]]
; CHECK-NEXT:  nop
; CHECK:       ba .LBB1_[[EXIT:[0-9]+]]
; CHECK-NEXT:  nop
; CHECK:       .LBB1_[[JUMP]]:
; CHECK:       .skip 131040
; CHECK:       jmp %g1
; CHECK-NEXT:  mov -8, %o7
; CHECK:       .LBB1_[[EXIT]]:
  %c = icmp eq i64 %n, 0
  br i1 %c, label %exit, label %jump, !prof !0

jump:
  call void asm sideeffect ".space 131040", ""()
  call void @llvm.fiber.jump(ptr %to, ptr null)
  unreachable

exit:
  ret i32 1
}

; The switch does not have a delay slot for the instructions around it, and the
; branch behind it cannot take an instruction from before the switch.
define void @loop(ptr %from, ptr %to, ptr %p, i32 %n) nounwind {
; CHECK-LABEL: loop:
; CHECK:       save
; CHECK:       .LBB2_[[LOOP:[0-9]+]]:
; CHECK:       stx %{{.*}}, [%{{[a-z0-9]+}}]
; CHECK:       .Lfiber_pc1:
; CHECK:       mov -8, %o7
; CHECK-NEXT:  .Lfiber_resume1:
; CHECK-NEXT:  ldx [%fp+{{[0-9]+}}], [[N:%[a-z0-9]+]]
; CHECK-NEXT:  addcc [[N]], -1, [[N]]
; CHECK-NEXT:  bne{{(,a)?}} %icc, .LBB2_[[LOOP]]
; CHECK-NEXT:  stx [[N]], [%fp+
; CHECK:       ret
entry:
  br label %body

body:
  %i = phi i32 [ 0, %entry ], [ %j, %body ]
  store volatile i64 0, ptr %p
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  %j = add i32 %i, 1
  %c = icmp eq i32 %j, %n
  br i1 %c, label %exit, label %body

exit:
  ret void
}

!0 = !{!"branch_weights", i32 1, i32 1000}
