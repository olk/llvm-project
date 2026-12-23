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
