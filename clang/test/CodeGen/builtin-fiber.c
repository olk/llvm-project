// RUN: %clang_cc1 -triple x86_64-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,X64
// RUN: %clang_cc1 -triple i386-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,X86

// The state of a new fiber: the stack pointer behind a return address of zero,
// a frame pointer of zero, and the address of the function that is called.

// CHECK-LABEL: @init(
// CHECK:         [[STATE:%.*]] = load ptr, ptr %state.addr
// CHECK-NEXT:    [[TOP:%.*]] = load ptr, ptr %top.addr
// CHECK-NEXT:    [[ENTRY:%.*]] = load ptr, ptr %entry.addr
// X64-NEXT:      [[SP:%.*]] = getelementptr inbounds i8, ptr [[TOP]], i64 -8
// X64-NEXT:      store ptr null, ptr [[SP]], align 8
// X64-NEXT:      store ptr [[SP]], ptr [[STATE]], align 8
// X64-NEXT:      [[FP:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 8
// X64-NEXT:      store ptr null, ptr [[FP]], align 8
// X64-NEXT:      [[PC:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 16
// X64-NEXT:      store ptr [[ENTRY]], ptr [[PC]], align 8
// X86-NEXT:      [[SP:%.*]] = getelementptr inbounds i8, ptr [[TOP]], i32 -4
// X86-NEXT:      store ptr null, ptr [[SP]], align 4
// X86-NEXT:      store ptr [[SP]], ptr [[STATE]], align 4
// X86-NEXT:      [[FP:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i32 4
// X86-NEXT:      store ptr null, ptr [[FP]], align 4
// X86-NEXT:      [[PC:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i32 8
// X86-NEXT:      store ptr [[ENTRY]], ptr [[PC]], align 4
// CHECK-NEXT:    ret void
void init(void *state, void *top, void (*entry)(void *, void *)) {
  __builtin_fiber_init(state, top, entry);
}

// CHECK-LABEL: @resume(
// CHECK:         [[FROM:%.*]] = load ptr, ptr %from.addr
// CHECK-NEXT:    [[TO:%.*]] = load ptr, ptr %to.addr
// CHECK-NEXT:    [[VALUE:%.*]] = load ptr, ptr %value.addr
// CHECK-NEXT:    [[RESULT:%.*]] = call ptr @llvm.fiber.switch(ptr [[FROM]], ptr [[TO]], ptr [[VALUE]])
// CHECK-NEXT:    ret ptr [[RESULT]]
void *resume(void *from, void *to, void *value) {
  return __builtin_fiber_switch(from, to, value);
}

// CHECK-LABEL: @finish(
// CHECK:         [[TO:%.*]] = load ptr, ptr %to.addr
// CHECK-NEXT:    [[VALUE:%.*]] = load ptr, ptr %value.addr
// CHECK-NEXT:    call void @llvm.fiber.jump(ptr [[TO]], ptr [[VALUE]])
// CHECK-NEXT:    unreachable
int finish(void *to, void *value) {
  return __builtin_fiber_jump(to, value), 1;
}
