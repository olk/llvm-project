; RUN: not llc < %s -mtriple=aarch64-linux-gnu -mattr=+sme -o /dev/null 2>&1 | FileCheck %s

; The streaming mode and the ZA state belong to the thread, not to a fiber.

declare ptr @llvm.fiber.switch(ptr, ptr, ptr)
declare void @llvm.fiber.jump(ptr, ptr)

define ptr @stream(ptr %from, ptr %to, ptr %value) "aarch64_pstate_sm_enabled" {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define ptr @stream_body(ptr %from, ptr %to, ptr %value) "aarch64_pstate_sm_body" {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define ptr @za_inout(ptr %from, ptr %to, ptr %value) "aarch64_inout_za" {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define ptr @za_new(ptr %from, ptr %to, ptr %value) "aarch64_new_za" {
  %result = call ptr @llvm.fiber.switch(ptr %from, ptr %to, ptr %value)
  ret ptr %result
}

define void @za_jump(ptr %to, ptr %value) "aarch64_inout_za" {
  call void @llvm.fiber.jump(ptr %to, ptr %value)
  unreachable
}

; CHECK: in function stream {{.*}}: switch between fibers in a streaming function
; CHECK: in function stream_body {{.*}}: switch between fibers in a streaming function
; CHECK: in function za_inout {{.*}}: switch between fibers in a function with ZA state
; CHECK: in function za_new {{.*}}: switch between fibers in a function with ZA state
; CHECK: in function za_jump {{.*}}: switch between fibers in a function with ZA state
