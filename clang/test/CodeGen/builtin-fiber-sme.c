// RUN: %clang_cc1 -triple arm64-apple-macosx11.0.0 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,BASE
// RUN: %clang_cc1 -triple arm64-apple-macosx11.0.0 -target-feature +sme -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,SME

// A switch ends a lazy save of ZA with a function that macOS only has in
// compiler-rt. It needs SME, so that only code for processors with SME calls it.

// CHECK-LABEL: @resume(
// BASE-NOT:      __arm_za_disable
// SME:           [[TPIDR2:%.*]] = call i64 @llvm.read_volatile_register.i64(metadata [[REG:![0-9]+]])
// SME-NEXT:      [[NULL:%.*]] = icmp eq i64 [[TPIDR2]], 0
// SME-NEXT:      br i1 [[NULL]], label %fiber_switch_continue, label %fiber_za_disable
// SME:         fiber_za_disable:
// SME-NEXT:      call void @__arm_za_disable()
// SME-NEXT:      br label %fiber_switch_continue
// SME:         fiber_switch_continue:
// CHECK:         call ptr @llvm.fiber.switch(
void *resume(void *from, void *to, void *value) {
  return __builtin_fiber_switch(from, to, value);
}

// CHECK-LABEL: @resume_sme(
// CHECK:         [[TPIDR2:%.*]] = call i64 @llvm.read_volatile_register.i64(metadata [[REG:![0-9]+]])
// CHECK-NEXT:    [[NULL:%.*]] = icmp eq i64 [[TPIDR2]], 0
// CHECK-NEXT:    br i1 [[NULL]], label %fiber_switch_continue, label %fiber_za_disable
// CHECK:       fiber_za_disable:
// CHECK-NEXT:    call void @__arm_za_disable()
// CHECK-NEXT:    br label %fiber_switch_continue
// CHECK:       fiber_switch_continue:
// CHECK-NEXT:    call void @llvm.fiber.jump(
__attribute__((target("sme"))) void resume_sme(void *to, void *value) {
  __builtin_fiber_jump(to, value);
}

// CHECK: [[REG]] = !{!"tpidr2_el0"}
