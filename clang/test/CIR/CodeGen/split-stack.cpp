// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -fsplit-stack -fclangir -emit-cir %s -o %t.cir
// RUN: FileCheck --input-file=%t.cir %s -check-prefix=CIR
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -fsplit-stack -fclangir -emit-llvm %s -o %t-cir.ll
// RUN: FileCheck --input-file=%t-cir.ll %s -check-prefix=LLVM
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -fsplit-stack -emit-llvm %s -o %t.ll
// RUN: FileCheck --input-file=%t.ll %s -check-prefix=LLVM

// CIR: cir.lowering_options = #cir.lowering_options<{{.*}}, split_stack = true>

int callee();

// The function that initializes a global variable has no declaration.
int global = callee();
// LLVM-DAG: define internal void @__cxx_global_var_init() #[[SPLIT:[0-9]+]]
// LLVM-DAG: define internal void @_GLOBAL__sub_I_{{.*}}() #[[SPLIT]]

int split() { return callee(); }
// LLVM-DAG: define{{.*}} i32 @_Z5splitv() #[[SPLIT_FN:[0-9]+]]

__attribute__((no_split_stack)) int noSplit() { return callee(); }
// CIR: cir.func{{.*}} @_Z7noSplitv(){{.*}}no_split_stack
// LLVM-DAG: define{{.*}} i32 @_Z7noSplitv() #[[NO_SPLIT:[0-9]+]]

// String attributes are sorted, so "split-stack" would precede
// "stack-protector-buffer-size".
// LLVM-DAG: attributes #[[SPLIT]] = {{{.*}} "split-stack" "stack-protector-buffer-size"
// LLVM-DAG: attributes #[[SPLIT_FN]] = {{{.*}} "split-stack" "stack-protector-buffer-size"
// LLVM-DAG: attributes #[[NO_SPLIT]] = {{{.*}} "no-trapping-math"="true" "stack-protector-buffer-size"
