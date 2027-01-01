; RUN: not llc -mtriple=riscv64-linux-gnu -filetype=null < %s 2>&1 | FileCheck %s

; CHECK: error: {{.*}} in function split void (): segmented stacks are not supported on this target
; CHECK-NOT: error:

define void @split() "split-stack" {
  ret void
}

define void @ordinary() {
  ret void
}
