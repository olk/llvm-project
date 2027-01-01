// RUN: %clang -### --target=x86_64-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s
// RUN: %clang -### --target=i386-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s
// RUN: %clang -### --target=x86_64-unknown-linux -m32 -fsplit-stack -c %s 2>&1 | FileCheck %s
// RUN: %clang -### --target=aarch64-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s
// RUN: %clang -### --target=aarch64_be-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s

// RUN: %clang -### --target=x86_64-linux-gnu -fsplit-stack -fclangir -c %s 2>&1 | FileCheck %s

// CHECK: "-cc1" {{.*}}"-fsplit-stack"

/// Targets without a stack check or without a field for the stack limit.

// RUN: not %clang -### --target=x86_64-linux-gnux32 -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=x86_64-linux-gnu -mx32 -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=x86_64-linux-musl -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=x86_64-linux-android -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=x86_64-freebsd -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=x86_64-apple-macosx -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=x86_64-windows-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=x86_64-windows-msvc -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=aarch64-linux-gnu_ilp32 -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=aarch64-linux-musl -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=aarch64-linux-android -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=aarch64-linux-pauthtest -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=aarch64-freebsd -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=arm64-apple-macosx -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=aarch64-windows-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=arm-linux-gnueabihf -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=powerpc64le-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=riscv64-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=s390x-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET

// TARGET:     error: unsupported option '-fsplit-stack' for target '{{.*}}'
// TARGET-NOT: "-fsplit-stack"

// RUN: %clang -### -Werror --target=riscv64-linux-gnu -fsplit-stack -fno-split-stack -c %s 2>&1 | FileCheck %s --check-prefix=DISABLED

// DISABLED:     "-cc1"
// DISABLED-NOT: "-fsplit-stack"

/// Options that break the stack check or its adjustment by the linker.

// RUN: not %clang -### --target=x86_64-linux-gnu -fsplit-stack -c %s \
// RUN:   -fsanitize=safe-stack -mcmodel=large 2>&1 | FileCheck %s --check-prefix=CONFLICT

// CONFLICT: error: invalid argument '-fsanitize=safe-stack' not allowed with '-fsplit-stack'
// CONFLICT: error: invalid argument '-mcmodel=large' not allowed with '-fsplit-stack'

// RUN: %clang -### --target=x86_64-linux-gnu -fsplit-stack -c %s \
// RUN:   -fno-sanitize=safe-stack -mcmodel=medium -fcf-protection=none \
// RUN:   -fsplit-machine-functions -fbasic-block-sections=all \
// RUN:   -fxray-instrument -pg -mfentry 2>&1 | FileCheck %s
// RUN: %clang -### --target=x86_64-linux-gnu -fsplit-stack -c %s \
// RUN:   -fpatchable-function-entry=2 -fcf-protection=full 2>&1 | FileCheck %s

// RUN: not %clang -### --target=aarch64-linux-gnu -fsplit-stack -c %s \
// RUN:   -fsanitize=safe-stack -mspeculative-load-hardening 2>&1 | FileCheck %s --check-prefix=CONFLICT-AARCH64
// RUN: not %clang -### --target=aarch64-linux-gnu -fsplit-stack -c %s \
// RUN:   -fsanitize=shadow-call-stack -ffixed-x18 2>&1 | FileCheck %s --check-prefix=CONFLICT-SCS

// CONFLICT-AARCH64: error: invalid argument '-fsanitize=safe-stack' not allowed with '-fsplit-stack'
// CONFLICT-AARCH64: error: invalid argument '-mspeculative-load-hardening' not allowed with '-fsplit-stack'
// CONFLICT-SCS: error: invalid argument '-fsanitize=shadow-call-stack' not allowed with '-fsplit-stack'

// RUN: %clang -### --target=aarch64-linux-gnu -fsplit-stack -c %s \
// RUN:   -mcmodel=large -fno-pic -mspeculative-load-hardening \
// RUN:   -mno-speculative-load-hardening -mbranch-protection=standard \
// RUN:   -fpatchable-function-entry=2 2>&1 | FileCheck %s

/// Offloading: only the code for the host uses segmented stacks.

// RUN: %clang -### --target=x86_64-linux-gnu -fsplit-stack -c -x cuda %s \
// RUN:   --offload-arch=sm_52 -nogpuinc -nogpulib 2>&1 | FileCheck %s --check-prefix=OFFLOAD
// RUN: %clang -### --target=x86_64-linux-gnu -fsplit-stack -c -x hip %s \
// RUN:   --offload-arch=gfx906 -nogpuinc -nogpulib 2>&1 | FileCheck %s --check-prefix=OFFLOAD

// OFFLOAD:     "-cc1" "-triple" "{{nvptx64|amdg}}
// OFFLOAD-NOT: "-fsplit-stack"
// OFFLOAD:     "-cc1" "-triple" "x86_64-unknown-linux-gnu"
// OFFLOAD-SAME: "-fsplit-stack"

// RUN: %clang -### --target=x86_64-linux-gnu -fsplit-stack -c -fopenmp %s \
// RUN:   --offload-arch=gfx906 -nogpulib 2>&1 | FileCheck %s --check-prefix=OPENMP

// OPENMP:      "-cc1" "-triple" "x86_64-unknown-linux-gnu"
// OPENMP-SAME: "-fsplit-stack"
// OPENMP:      "-cc1" "-triple" "amdg
// OPENMP-NOT:  "-fsplit-stack"
// OPENMP:      "-cc1" "-triple" "x86_64-unknown-linux-gnu"
// OPENMP-SAME: "-fsplit-stack"
