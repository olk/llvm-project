// RUN: %clang_cc1 -triple aarch64-linux-gnu -fsplit-stack -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple x86_64-linux-gnu -fsplit-stack -emit-llvm -o - %s | FileCheck %s

// In static programs, the resolver of an ifunc can run before the thread pointer
// is set. So it does not check the stack.

#ifdef __aarch64__
__attribute__((target_clones("default", "sve")))
#else
__attribute__((target_clones("default", "avx2")))
#endif
int clones(int X) { return X; }

static int impl(int X) { return X; }
static int (*resolve(void))(int) { return impl; }
int function(int) __attribute__((ifunc("resolve")));

int main(void) { return clones(0) + function(0); }

// CHECK-DAG: define {{.*}} @main() [[MAIN:#[0-9]+]] {
// CHECK-DAG: define {{.*}} @resolve() [[RESOLVE:#[0-9]+]] {
// CHECK-DAG: define {{.*}} @clones.resolver() [[CLONES:#[0-9]+]] comdat {
// CHECK-DAG: attributes [[MAIN]] = { {{.*}} "no-trapping-math"="true" "split-stack" "stack-protector-buffer-size"
// CHECK-DAG: attributes [[RESOLVE]] = { {{.*}} "no-trapping-math"="true" "stack-protector-buffer-size"
// CHECK-DAG: attributes [[CLONES]] = { disable_sanitizer_instrumentation }
