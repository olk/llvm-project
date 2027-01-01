; RUN: llc < %s -mtriple=aarch64-linux-gnu -pre-RA-sched=fast -stop-after=finalize-isel | FileCheck %s

; The address of the variadic arguments has to be copied from X9 before it is
; used, also if the scheduler does not keep the order of the IR.

; CHECK:      [[LIVEIN:%[0-9]+]]:gpr64 = COPY $x9
; CHECK:      [[POINTER:%[0-9]+]]:gpr64common = COPY [[LIVEIN]]
; CHECK-NEXT: ADDXri [[POINTER]], 8, 0
define void @f([8 x i64] %a, i64 %b, ...) "split-stack" {
  %ap = alloca { ptr, ptr, ptr, i32, i32 }
  call void @llvm.va_start.p0(ptr %ap)
  call void @use(ptr %ap)
  ret void
}

declare void @use(ptr)
