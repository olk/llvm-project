// RUN: %clang -### --target=x86_64-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s
// RUN: %clang -### --target=i386-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s
// RUN: %clang -### --target=x86_64-unknown-linux -m32 -fsplit-stack -c %s 2>&1 | FileCheck %s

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
// RUN: not %clang -### --target=aarch64-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=arm-linux-gnueabihf -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=powerpc64le-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=riscv64-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang -### --target=s390x-linux-gnu -fsplit-stack -c %s 2>&1 | FileCheck %s --check-prefix=TARGET

// TARGET:     error: unsupported option '-fsplit-stack' for target '{{.*}}'
// TARGET-NOT: "-fsplit-stack"

// RUN: %clang -### -Werror --target=aarch64-linux-gnu -fsplit-stack -fno-split-stack -c %s 2>&1 | FileCheck %s --check-prefix=DISABLED

// DISABLED:     "-cc1"
// DISABLED-NOT: "-fsplit-stack"

/// Options that break the stack check or its adjustment by the linker.

// RUN: not %clang -### --target=x86_64-linux-gnu -fsplit-stack -c %s \
// RUN:   -fsanitize=safe-stack -fxray-instrument -mfentry -fsplit-machine-functions \
// RUN:   -fbasic-block-sections=all -mcmodel=large -fcf-protection -fclangir \
// RUN:   2>&1 | FileCheck %s --check-prefix=CONFLICT
// RUN: not %clang -### --target=x86_64-linux-gnu -fsplit-stack -c %s \
// RUN:   -fpatchable-function-entry=2 -fcf-protection=branch \
// RUN:   -fbasic-block-sections=list=%s 2>&1 | FileCheck %s --check-prefix=CONFLICT2
// RUN: not %clang -### --target=x86_64-linux-gnu -fsplit-stack -c %s \
// RUN:   -fcf-protection=return 2>&1 | FileCheck %s --check-prefix=CONFLICT3

// CONFLICT:  error: invalid argument '-fsanitize=safe-stack' not allowed with '-fsplit-stack'
// CONFLICT:  error: invalid argument '-fxray-instrument' not allowed with '-fsplit-stack'
// CONFLICT:  error: invalid argument '-mfentry' not allowed with '-fsplit-stack'
// CONFLICT:  error: invalid argument '-fsplit-machine-functions' not allowed with '-fsplit-stack'
// CONFLICT:  error: invalid argument '-fbasic-block-sections=all' not allowed with '-fsplit-stack'
// CONFLICT:  error: invalid argument '-mcmodel=large' not allowed with '-fsplit-stack'
// CONFLICT:  error: invalid argument '-fcf-protection' not allowed with '-fsplit-stack'
// CONFLICT:  error: invalid argument '-fclangir' not allowed with '-fsplit-stack'

// CONFLICT2: error: invalid argument '-fpatchable-function-entry=2' not allowed with '-fsplit-stack'
// CONFLICT2: error: invalid argument '-fbasic-block-sections=list={{.*}}' not allowed with '-fsplit-stack'
// CONFLICT2: error: invalid argument '-fcf-protection=branch' not allowed with '-fsplit-stack'

// CONFLICT3: error: invalid argument '-fcf-protection=return' not allowed with '-fsplit-stack'

// RUN: %clang -### --target=x86_64-linux-gnu -fsplit-stack -c %s \
// RUN:   -fno-sanitize=safe-stack -fno-xray-instrument -fno-split-machine-functions \
// RUN:   -fbasic-block-sections=none -mcmodel=medium -fcf-protection=none -fno-clangir \
// RUN:   2>&1 | FileCheck %s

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
