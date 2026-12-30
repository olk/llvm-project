; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -mcpu=pwr8 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -mcpu=pwr9 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -mcpu=pwr10 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64le-linux-gnu -mcpu=pwr9 -relocation-model=pic -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -mcpu=970 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -mcpu=pwr7 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -mcpu=pwr10 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -mtriple=powerpc64-linux-gnu -mcpu=pwr8 -target-abi=elfv2 -ppc-asm-full-reg-names -verify-machineinstrs | FileCheck %s

; A switch preserves only r1, r2, r30 and r31. The other registers that a call
; preserves have to be saved for the caller of the function, and values in them
; have to be loaded again behind the switch.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @use(ptr, ptr)

define void @callee_saved(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: callee_saved:
; CHECK-DAG:   mfcr r12
; CHECK-DAG:   stw r12, 8(r1)
; CHECK-DAG:   std r14,
; CHECK-DAG:   std r15,
; CHECK-DAG:   std r16,
; CHECK-DAG:   std r17,
; CHECK-DAG:   std r18,
; CHECK-DAG:   std r19,
; CHECK-DAG:   std r20,
; CHECK-DAG:   std r21,
; CHECK-DAG:   std r22,
; CHECK-DAG:   std r23,
; CHECK-DAG:   std r24,
; CHECK-DAG:   std r25,
; CHECK-DAG:   std r26,
; CHECK-DAG:   std r27,
; CHECK-DAG:   std r28,
; CHECK-DAG:   std r29,
; CHECK-DAG:   stfd f14,
; CHECK-DAG:   stfd f15,
; CHECK-DAG:   stfd f16,
; CHECK-DAG:   stfd f17,
; CHECK-DAG:   stfd f18,
; CHECK-DAG:   stfd f19,
; CHECK-DAG:   stfd f20,
; CHECK-DAG:   stfd f21,
; CHECK-DAG:   stfd f22,
; CHECK-DAG:   stfd f23,
; CHECK-DAG:   stfd f24,
; CHECK-DAG:   stfd f25,
; CHECK-DAG:   stfd f26,
; CHECK-DAG:   stfd f27,
; CHECK-DAG:   stfd f28,
; CHECK-DAG:   stfd f29,
; CHECK-DAG:   stfd f30,
; CHECK-DAG:   stfd f31,
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs52|v20),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs53|v21),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs54|v22),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs55|v23),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs56|v24),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs57|v25),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs58|v26),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs59|v27),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs60|v28),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs61|v29),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs62|v30),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs63|v31),}}
; CHECK:       bcl 20, 31, .Lfiber_pc0
; CHECK:       .Lfiber_resume0:
; CHECK-NEXT:  ld r30, 32(r3)
; CHECK-DAG:   ld r14,
; CHECK-DAG:   ld r15,
; CHECK-DAG:   ld r16,
; CHECK-DAG:   ld r17,
; CHECK-DAG:   ld r18,
; CHECK-DAG:   ld r19,
; CHECK-DAG:   ld r20,
; CHECK-DAG:   ld r21,
; CHECK-DAG:   ld r22,
; CHECK-DAG:   ld r23,
; CHECK-DAG:   ld r24,
; CHECK-DAG:   ld r25,
; CHECK-DAG:   ld r26,
; CHECK-DAG:   ld r27,
; CHECK-DAG:   ld r28,
; CHECK-DAG:   ld r29,
; CHECK-DAG:   lfd f14,
; CHECK-DAG:   lfd f15,
; CHECK-DAG:   lfd f16,
; CHECK-DAG:   lfd f17,
; CHECK-DAG:   lfd f18,
; CHECK-DAG:   lfd f19,
; CHECK-DAG:   lfd f20,
; CHECK-DAG:   lfd f21,
; CHECK-DAG:   lfd f22,
; CHECK-DAG:   lfd f23,
; CHECK-DAG:   lfd f24,
; CHECK-DAG:   lfd f25,
; CHECK-DAG:   lfd f26,
; CHECK-DAG:   lfd f27,
; CHECK-DAG:   lfd f28,
; CHECK-DAG:   lfd f29,
; CHECK-DAG:   lfd f30,
; CHECK-DAG:   lfd f31,
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs52|v20),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs53|v21),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs54|v22),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs55|v23),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs56|v24),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs57|v25),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs58|v26),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs59|v27),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs60|v28),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs61|v29),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs62|v30),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs63|v31),}}
; CHECK-DAG:   lwz r12, 8(r1)
; CHECK-DAG:   {{mtcrf 56, r12|mtocrf 8, r12}}
; CHECK:       blr
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  ret void
}

; One of these values can be in r30 and another one in r31 during the switch.
define void @integers(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: integers:
; CHECK:       # set
; CHECK-DAG:   {{std r14,|mr r3[01], r14$}}
; CHECK-DAG:   {{std r15,|mr r3[01], r15$}}
; CHECK-DAG:   {{std r16,|mr r3[01], r16$}}
; CHECK-DAG:   {{std r17,|mr r3[01], r17$}}
; CHECK-DAG:   {{std r18,|mr r3[01], r18$}}
; CHECK-DAG:   {{std r19,|mr r3[01], r19$}}
; CHECK-DAG:   {{std r20,|mr r3[01], r20$}}
; CHECK-DAG:   {{std r21,|mr r3[01], r21$}}
; CHECK-DAG:   {{std r22,|mr r3[01], r22$}}
; CHECK-DAG:   {{std r23,|mr r3[01], r23$}}
; CHECK-DAG:   {{std r24,|mr r3[01], r24$}}
; CHECK-DAG:   {{std r25,|mr r3[01], r25$}}
; CHECK-DAG:   {{std r26,|mr r3[01], r26$}}
; CHECK-DAG:   {{std r27,|mr r3[01], r27$}}
; CHECK-DAG:   {{std r28,|mr r3[01], r28$}}
; CHECK-DAG:   {{std r29,|mr r3[01], r29$}}
; CHECK:       bcl 20, 31, .Lfiber_pc1
; CHECK:       .Lfiber_resume1:
; CHECK-NEXT:  ld r30, 32(r3)
; CHECK-DAG:   {{ld|mr}} r14,
; CHECK-DAG:   {{ld|mr}} r15,
; CHECK-DAG:   {{ld|mr}} r16,
; CHECK-DAG:   {{ld|mr}} r17,
; CHECK-DAG:   {{ld|mr}} r18,
; CHECK-DAG:   {{ld|mr}} r19,
; CHECK-DAG:   {{ld|mr}} r20,
; CHECK-DAG:   {{ld|mr}} r21,
; CHECK-DAG:   {{ld|mr}} r22,
; CHECK-DAG:   {{ld|mr}} r23,
; CHECK-DAG:   {{ld|mr}} r24,
; CHECK-DAG:   {{ld|mr}} r25,
; CHECK-DAG:   {{ld|mr}} r26,
; CHECK-DAG:   {{ld|mr}} r27,
; CHECK-DAG:   {{ld|mr}} r28,
; CHECK-DAG:   {{ld|mr}} r29,
; CHECK:       # get
  %v = call { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } asm sideeffect "# set", "={r14},={r15},={r16},={r17},={r18},={r19},={r20},={r21},={r22},={r23},={r24},={r25},={r26},={r27},={r28},={r29},={r30},={r31}"()
  %v14 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 0
  %v15 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 1
  %v16 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 2
  %v17 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 3
  %v18 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 4
  %v19 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 5
  %v20 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 6
  %v21 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 7
  %v22 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 8
  %v23 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 9
  %v24 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 10
  %v25 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 11
  %v26 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 12
  %v27 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 13
  %v28 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 14
  %v29 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 15
  %v30 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 16
  %v31 = extractvalue { i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64, i64 } %v, 17
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  call void asm sideeffect "# get", "{r14},{r15},{r16},{r17},{r18},{r19},{r20},{r21},{r22},{r23},{r24},{r25},{r26},{r27},{r28},{r29},{r30},{r31}"(i64 %v14, i64 %v15, i64 %v16, i64 %v17, i64 %v18, i64 %v19, i64 %v20, i64 %v21, i64 %v22, i64 %v23, i64 %v24, i64 %v25, i64 %v26, i64 %v27, i64 %v28, i64 %v29, i64 %v30, i64 %v31)
  ret void
}

define void @floats(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: floats:
; CHECK:       # set
; CHECK-DAG:   {{stfd|stxsdx}} f14,
; CHECK-DAG:   {{stfd|stxsdx}} f15,
; CHECK-DAG:   {{stfd|stxsdx}} f16,
; CHECK-DAG:   {{stfd|stxsdx}} f17,
; CHECK-DAG:   {{stfd|stxsdx}} f18,
; CHECK-DAG:   {{stfd|stxsdx}} f19,
; CHECK-DAG:   {{stfd|stxsdx}} f20,
; CHECK-DAG:   {{stfd|stxsdx}} f21,
; CHECK-DAG:   {{stfd|stxsdx}} f22,
; CHECK-DAG:   {{stfd|stxsdx}} f23,
; CHECK-DAG:   {{stfd|stxsdx}} f24,
; CHECK-DAG:   {{stfd|stxsdx}} f25,
; CHECK-DAG:   {{stfd|stxsdx}} f26,
; CHECK-DAG:   {{stfd|stxsdx}} f27,
; CHECK-DAG:   {{stfd|stxsdx}} f28,
; CHECK-DAG:   {{stfd|stxsdx}} f29,
; CHECK-DAG:   {{stfd|stxsdx}} f30,
; CHECK-DAG:   {{stfd|stxsdx}} f31,
; CHECK:       bcl 20, 31, .Lfiber_pc2
; CHECK:       .Lfiber_resume2:
; CHECK-NEXT:  ld r30, 32(r3)
; CHECK-DAG:   {{lfd|lxsdx}} f14,
; CHECK-DAG:   {{lfd|lxsdx}} f15,
; CHECK-DAG:   {{lfd|lxsdx}} f16,
; CHECK-DAG:   {{lfd|lxsdx}} f17,
; CHECK-DAG:   {{lfd|lxsdx}} f18,
; CHECK-DAG:   {{lfd|lxsdx}} f19,
; CHECK-DAG:   {{lfd|lxsdx}} f20,
; CHECK-DAG:   {{lfd|lxsdx}} f21,
; CHECK-DAG:   {{lfd|lxsdx}} f22,
; CHECK-DAG:   {{lfd|lxsdx}} f23,
; CHECK-DAG:   {{lfd|lxsdx}} f24,
; CHECK-DAG:   {{lfd|lxsdx}} f25,
; CHECK-DAG:   {{lfd|lxsdx}} f26,
; CHECK-DAG:   {{lfd|lxsdx}} f27,
; CHECK-DAG:   {{lfd|lxsdx}} f28,
; CHECK-DAG:   {{lfd|lxsdx}} f29,
; CHECK-DAG:   {{lfd|lxsdx}} f30,
; CHECK-DAG:   {{lfd|lxsdx}} f31,
; CHECK:       # get
  %v = call { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } asm sideeffect "# set", "={f14},={f15},={f16},={f17},={f18},={f19},={f20},={f21},={f22},={f23},={f24},={f25},={f26},={f27},={f28},={f29},={f30},={f31}"()
  %v14 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 0
  %v15 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 1
  %v16 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 2
  %v17 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 3
  %v18 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 4
  %v19 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 5
  %v20 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 6
  %v21 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 7
  %v22 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 8
  %v23 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 9
  %v24 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 10
  %v25 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 11
  %v26 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 12
  %v27 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 13
  %v28 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 14
  %v29 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 15
  %v30 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 16
  %v31 = extractvalue { double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double, double } %v, 17
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  call void asm sideeffect "# get", "{f14},{f15},{f16},{f17},{f18},{f19},{f20},{f21},{f22},{f23},{f24},{f25},{f26},{f27},{f28},{f29},{f30},{f31}"(double %v14, double %v15, double %v16, double %v17, double %v18, double %v19, double %v20, double %v21, double %v22, double %v23, double %v24, double %v25, double %v26, double %v27, double %v28, double %v29, double %v30, double %v31)
  ret void
}

define void @vectors(ptr %from, ptr %to) nounwind {
; CHECK-LABEL: vectors:
; CHECK:       # set
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs52|v20),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs53|v21),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs54|v22),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs55|v23),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs56|v24),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs57|v25),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs58|v26),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs59|v27),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs60|v28),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs61|v29),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs62|v30),}}
; CHECK-DAG:   {{st(xv|xvd2x|vx) (vs63|v31),}}
; CHECK:       bcl 20, 31, .Lfiber_pc3
; CHECK:       .Lfiber_resume3:
; CHECK-NEXT:  ld r30, 32(r3)
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs52|v20),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs53|v21),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs54|v22),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs55|v23),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs56|v24),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs57|v25),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs58|v26),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs59|v27),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs60|v28),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs61|v29),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs62|v30),}}
; CHECK-DAG:   {{l(xv|xvd2x|vx) (vs63|v31),}}
; CHECK:       # get
  %v = call { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } asm sideeffect "# set", "={v20},={v21},={v22},={v23},={v24},={v25},={v26},={v27},={v28},={v29},={v30},={v31}"()
  %v20 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 0
  %v21 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 1
  %v22 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 2
  %v23 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 3
  %v24 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 4
  %v25 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 5
  %v26 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 6
  %v27 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 7
  %v28 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 8
  %v29 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 9
  %v30 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 10
  %v31 = extractvalue { <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32>, <4 x i32> } %v, 11
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  call void asm sideeffect "# get", "{v20},{v21},{v22},{v23},{v24},{v25},{v26},{v27},{v28},{v29},{v30},{v31}"(<4 x i32> %v20, <4 x i32> %v21, <4 x i32> %v22, <4 x i32> %v23, <4 x i32> %v24, <4 x i32> %v25, <4 x i32> %v26, <4 x i32> %v27, <4 x i32> %v28, <4 x i32> %v29, <4 x i32> %v30, <4 x i32> %v31)
  ret void
}

; The condition would stay in cr2 during a call.
define i64 @condition(ptr %from, ptr %to, i64 %a, i64 %b) nounwind {
; CHECK-LABEL: condition:
; CHECK:       # before
; CHECK:       bcl 20, 31, .Lfiber_pc4
; CHECK:       .Lfiber_resume4:
; CHECK-NEXT:  ld r30, 32(r3)
; CHECK:       lwz [[CR:r[0-9]+]], {{[0-9]+}}(r1)
; CHECK:       mtocrf {{[0-9]+}}, [[CR]]
; CHECK:       # behind
  %c = icmp slt i64 %a, %b
  call void asm sideeffect "# before $0", "^wc"(i1 %c)
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr null)
  call void asm sideeffect "# behind $0", "^wc"(i1 %c)
  ret i64 %b
}

; r30 is the base pointer, and r31 the frame pointer. Both are needed to leave
; the function.
define void @base_pointer(i32 %n, ptr %to) nounwind {
; CHECK-LABEL: base_pointer:
; CHECK:       mr r30, r1
; CHECK:       std{{ux|u}} r1,
; CHECK:       mr r31, r1
; CHECK:       bcl 20, 31, .Lfiber_pc5
; CHECK:       .Lfiber_resume5:
; CHECK-NEXT:  ld r30, 32(r3)
; CHECK:       {{ld|addi}} r3, {{.*}}r31
; CHECK:       bl use
; CHECK:       mr r1, r30
; CHECK:       blr
  %vla = alloca i32, i32 %n, align 16
  %buf = alloca [128 x i8], align 64
  call void @use(ptr %buf, ptr %vla)
  %from = alloca [6 x ptr], align 8
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %from)
  call void @use(ptr %buf, ptr %vla)
  ret void
}

define ptr @frame_pointer(ptr %from, ptr %to, ptr %value) nounwind "frame-pointer"="all" {
; CHECK-LABEL: frame_pointer:
; CHECK:       mr r31, r1
; CHECK:       bcl 20, 31, .Lfiber_pc6
; CHECK:       .Lfiber_resume6:
; CHECK-NEXT:  ld r30, 32(r3)
; CHECK:       lfd f{{[0-9]+}}, {{[0-9]+}}(r31)
; CHECK:       blr
  %r = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %r
}
