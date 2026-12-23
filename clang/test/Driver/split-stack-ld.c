// Test split stack ld flags.
//
// RUN: %clang -### %s 2>&1 \
// RUN:     --target=i386-unknown-linux -fsplit-stack \
// RUN:     --rtlib=libgcc --unwindlib=libgcc \
// RUN:     -resource-dir=%S/Inputs/resource_dir \
// RUN:     --sysroot=%S/Inputs/basic_linux_tree \
// RUN:   | FileCheck --check-prefix=CHECK-LINUX-I386 %s
//
// CHECK-LINUX-I386: "--wrap=pthread_create"
//
// RUN: %clang -### %s 2>&1 \
// RUN:     --target=x86_64-unknown-linux -fsplit-stack \
// RUN:     --rtlib=libgcc --unwindlib=libgcc \
// RUN:     -resource-dir=%S/Inputs/resource_dir \
// RUN:     --sysroot=%S/Inputs/basic_linux_tree \
// RUN:   | FileCheck --check-prefix=CHECK-LINUX-X86-64 %s
//
// CHECK-LINUX-X86-64: "--wrap=pthread_create"

// The last option wins, as in the compile step.
//
// RUN: %clang -### %s 2>&1 \
// RUN:     --target=x86_64-unknown-linux -fsplit-stack -fno-split-stack \
// RUN:     -resource-dir=%S/Inputs/resource_dir \
// RUN:     --sysroot=%S/Inputs/basic_linux_tree \
// RUN:   | FileCheck --check-prefix=CHECK-NO-SPLIT-STACK %s
//
// CHECK-NO-SPLIT-STACK: "-cc1"
// CHECK-NO-SPLIT-STACK-NOT: "-fsplit-stack"
// CHECK-NO-SPLIT-STACK-NOT: "--wrap=pthread_create"

// Only libgcc has the runtime.
//
// RUN: not %clang -### %s 2>&1 \
// RUN:     --target=x86_64-unknown-linux -fsplit-stack --rtlib=compiler-rt \
// RUN:     -resource-dir=%S/Inputs/resource_dir \
// RUN:     --sysroot=%S/Inputs/basic_linux_tree \
// RUN:   | FileCheck --check-prefix=CHECK-COMPILER-RT %s
//
// CHECK-COMPILER-RT: error: invalid argument '--rtlib=compiler-rt' not allowed with '-fsplit-stack'
//
// RUN: not %clang -### %s 2>&1 \
// RUN:     --target=x86_64-unknown-linux -fsplit-stack \
// RUN:     --rtlib=libgcc --unwindlib=libunwind \
// RUN:     -resource-dir=%S/Inputs/resource_dir \
// RUN:     --sysroot=%S/Inputs/basic_linux_tree \
// RUN:   | FileCheck --check-prefix=CHECK-LIBUNWIND %s
//
// CHECK-LIBUNWIND: error: invalid argument '--unwindlib=libunwind' not allowed with '-fsplit-stack'
