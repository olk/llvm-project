// RUN: %clang_cc1 -triple x86_64-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,X64
// RUN: %clang_cc1 -triple x86_64-apple-macosx11.0.0 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,X64
// RUN: %clang_cc1 -triple i386-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,X86
// RUN: %clang_cc1 -triple aarch64-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,A64,ZA
// RUN: %clang_cc1 -triple arm64-apple-macosx11.0.0 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,A64 --implicit-check-not=__arm_za_disable
// RUN: %clang_cc1 -triple riscv64-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,RV
// RUN: %clang_cc1 -triple loongarch64-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,LA
// RUN: %clang_cc1 -triple s390x-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,S390
// RUN: %clang_cc1 -triple powerpc64le-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,ELFV2
// RUN: %clang_cc1 -triple powerpc64-linux-gnu -target-abi elfv2 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,ELFV2
// RUN: %clang_cc1 -triple powerpc64-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,ELFV1
// RUN: %clang_cc1 -triple powerpc64le-linux-gnu -target-abi elfv1 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,ELFV1
// RUN: %clang_cc1 -triple mipsel-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,MIPS,O32 -DALIGN=4 '-D#W=4'
// RUN: %clang_cc1 -triple mips64-linux-gnu -target-abi o32 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,MIPS,O32 -DALIGN=4 '-D#W=4'
// RUN: %clang_cc1 -triple mips64el-linux-gnuabi64 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,MIPS,N64 -DALIGN=8 '-D#W=8'
// RUN: %clang_cc1 -triple sparc64-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,SPARC64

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
// A64-NEXT:      store ptr [[TOP]], ptr [[STATE]], align 8
// A64-NEXT:      [[FP:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 8
// A64-NEXT:      store ptr null, ptr [[FP]], align 8
// A64-NEXT:      [[PC:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 16
// A64-NEXT:      store ptr [[ENTRY]], ptr [[PC]], align 8
// RV-NEXT:       store ptr [[TOP]], ptr [[STATE]], align 8
// RV-NEXT:       [[FP:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 8
// RV-NEXT:       store ptr null, ptr [[FP]], align 8
// RV-NEXT:       [[PC:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 16
// RV-NEXT:       store ptr [[ENTRY]], ptr [[PC]], align 8
// LA-NEXT:       store ptr [[TOP]], ptr [[STATE]], align 8
// LA-NEXT:       [[FP:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 8
// LA-NEXT:       store ptr null, ptr [[FP]], align 8
// LA-NEXT:       [[PC:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 16
// LA-NEXT:       store ptr [[ENTRY]], ptr [[PC]], align 8
// S390-NEXT:    [[SP:%.*]] = getelementptr inbounds i8, ptr [[TOP]], i64 -160
// S390-NEXT:    store ptr null, ptr [[SP]], align 16
// S390-NEXT:    store ptr [[SP]], ptr [[STATE]], align 8
// S390-NEXT:    [[FP:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 8
// S390-NEXT:    store ptr null, ptr [[FP]], align 8
// S390-NEXT:    [[PC:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 16
// S390-NEXT:    store ptr [[ENTRY]], ptr [[PC]], align 8
// S390-NEXT:    [[W3:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 24
// S390-NEXT:    store ptr null, ptr [[W3]], align 8
// S390-NEXT:    [[W4:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 32
// S390-NEXT:    store ptr null, ptr [[W4]], align 8
// ELFV2-NEXT:    [[SP:%.*]] = getelementptr inbounds i8, ptr [[TOP]], i64 -32
// ELFV2-NEXT:    store ptr null, ptr [[SP]], align 16
// ELFV2-NEXT:    store ptr [[SP]], ptr [[STATE]], align 8
// ELFV2-NEXT:    [[FP:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 8
// ELFV2-NEXT:    store ptr null, ptr [[FP]], align 8
// ELFV2-NEXT:    [[PC:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 16
// ELFV2-NEXT:    store ptr [[ENTRY]], ptr [[PC]], align 8
// ELFV2-NEXT:    [[TOC:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 24
// ELFV2-NEXT:    store ptr null, ptr [[TOC]], align 8
// ELFV1-NEXT:    [[SP:%.*]] = getelementptr inbounds i8, ptr [[TOP]], i64 -112
// ELFV1-NEXT:    store ptr null, ptr [[SP]], align 16
// ELFV1-NEXT:    [[CODE:%.*]] = load ptr, ptr [[ENTRY]], align 8
// ELFV1-NEXT:    [[ENTRY1:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[ENTRY]], i64 8
// ELFV1-NEXT:    [[ENTRYTOC:%.*]] = load ptr, ptr [[ENTRY1]], align 8
// ELFV1-NEXT:    store ptr [[SP]], ptr [[STATE]], align 8
// ELFV1-NEXT:    [[FP:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 8
// ELFV1-NEXT:    store ptr null, ptr [[FP]], align 8
// ELFV1-NEXT:    [[PC:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 16
// ELFV1-NEXT:    store ptr [[CODE]], ptr [[PC]], align 8
// ELFV1-NEXT:    [[TOC:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 24
// ELFV1-NEXT:    store ptr [[ENTRYTOC]], ptr [[TOC]], align 8
// O32-NEXT:      [[SP:%.*]] = getelementptr inbounds i8, ptr [[TOP]], i32 -16
// MIPS-NEXT:     [[GPVALUE:%.*]] = call ptr asm "move $0, $$28", "=r,~{$1}"()
// O32-NEXT:      store ptr [[SP]], ptr [[STATE]], align 4
// N64-NEXT:      store ptr [[TOP]], ptr [[STATE]], align 8
// MIPS-NEXT:     [[FP:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i{{32|64}} [[#W]]
// MIPS-NEXT:     store ptr null, ptr [[FP]], align [[ALIGN]]
// MIPS-NEXT:     [[PC:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i{{32|64}} [[#mul(W,2)]]
// MIPS-NEXT:     store ptr [[ENTRY]], ptr [[PC]], align [[ALIGN]]
// MIPS-NEXT:     [[GP:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i{{32|64}} [[#mul(W,3)]]
// MIPS-NEXT:     store ptr [[GPVALUE]], ptr [[GP]], align [[ALIGN]]
// SPARC64-NEXT:  [[SP:%.*]] = getelementptr i8, ptr [[TOP]], i64 -2223
// SPARC64-NEXT:  store ptr [[SP]], ptr [[STATE]], align 8
// SPARC64-NEXT:  [[FP:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 8
// SPARC64-NEXT:  store ptr null, ptr [[FP]], align 8
// SPARC64-NEXT:  [[PC:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 16
// SPARC64-NEXT:  store ptr [[ENTRY]], ptr [[PC]], align 8
// SPARC64-NEXT:  [[RA:%.*]] = getelementptr inbounds{{.*}} i8, ptr [[STATE]], i64 24
// SPARC64-NEXT:  store ptr null, ptr [[RA]], align 8
// CHECK-NEXT:    ret void
void init(void *state, void *top, void (*entry)(void *, void *)) {
  __builtin_fiber_init(state, top, entry);
}

// CHECK-LABEL: @resume(
// CHECK:         [[FROM:%.*]] = load ptr, ptr %from.addr
// CHECK-NEXT:    [[TO:%.*]] = load ptr, ptr %to.addr
// CHECK-NEXT:    [[VALUE:%.*]] = load ptr, ptr %value.addr
// ZA-NEXT:       [[ZA_NULL:%.*]] = icmp eq ptr @__arm_za_disable, null
// ZA-NEXT:       br i1 [[ZA_NULL]], label %fiber_switch_continue, label %fiber_za_disable
// ZA:          fiber_za_disable:
// ZA-NEXT:       call void @__arm_za_disable()
// ZA-NEXT:       br label %fiber_switch_continue
// ZA:          fiber_switch_continue:
// CHECK-NEXT:    [[RESULT:%.*]] = call ptr @llvm.fiber.switch(ptr [[FROM]], ptr [[TO]], ptr [[VALUE]])
// CHECK-NEXT:    ret ptr [[RESULT]]
// ZA:          declare extern_weak void @__arm_za_disable()
void *resume(void *from, void *to, void *value) {
  return __builtin_fiber_switch(from, to, value);
}

// CHECK-LABEL: @finish(
// CHECK:         [[TO:%.*]] = load ptr, ptr %to.addr
// CHECK-NEXT:    [[VALUE:%.*]] = load ptr, ptr %value.addr
// ZA-NEXT:       [[ZA_NULL:%.*]] = icmp eq ptr @__arm_za_disable, null
// ZA-NEXT:       br i1 [[ZA_NULL]], label %fiber_switch_continue, label %fiber_za_disable
// ZA:          fiber_za_disable:
// ZA-NEXT:       call void @__arm_za_disable()
// ZA-NEXT:       br label %fiber_switch_continue
// ZA:          fiber_switch_continue:
// CHECK-NEXT:    call void @llvm.fiber.jump(ptr [[TO]], ptr [[VALUE]])
// CHECK-NEXT:    unreachable
int finish(void *to, void *value) {
  return __builtin_fiber_jump(to, value), 1;
}
