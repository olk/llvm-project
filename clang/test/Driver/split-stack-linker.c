// UNSUPPORTED: system-windows

/// GNU ld does not adjust the stack checks of functions that call code without
/// -fsplit-stack. Prefer lld, unless the user chooses a linker.

// RUN: rm -rf %t && mkdir -p %t/lld %t/ld %t/link
// RUN: touch %t/lld/ld.lld %t/lld/ld %t/ld/ld %t/a.o
// RUN: chmod +x %t/lld/ld.lld %t/lld/ld %t/ld/ld
// RUN: ln -s ../lld/ld.lld %t/link/ld

// RUN: env PATH= %clang -### -Werror --target=x86_64-linux-gnu -fsplit-stack %s \
// RUN:   -fuse-ld= -B%t/lld 2>&1 | FileCheck %s --check-prefix=LLD
// RUN: env PATH= %clang -### -Werror --target=i386-linux-gnu -fsplit-stack %s \
// RUN:   -fuse-ld= -B%t/lld 2>&1 | FileCheck %s --check-prefix=LLD
// RUN: env PATH= %clang -### -Werror --target=aarch64-linux-gnu -fsplit-stack %s \
// RUN:   -fuse-ld= -B%t/lld 2>&1 | FileCheck %s --check-prefix=LLD

// LLD: "{{[^"]*}}/ld.lld"

// RUN: env PATH= %clang -### -Werror --target=x86_64-linux-gnu -fsplit-stack %s \
// RUN:   -fuse-ld=ld -B%t/lld 2>&1 | FileCheck %s --check-prefix=LD
// RUN: env PATH= %clang -### -Werror --target=x86_64-linux-gnu -fsplit-stack %s \
// RUN:   --ld-path=%t/lld/ld -B%t/lld 2>&1 | FileCheck %s --check-prefix=LD
// RUN: env PATH= %clang -### -Werror --target=x86_64-linux-gnu -fsplit-stack \
// RUN:   -fno-split-stack %s -fuse-ld= -B%t/lld 2>&1 | FileCheck %s --check-prefix=LD

// LD: "{{[^"]*}}/ld"

/// Warn if the default linker is not lld.

// RUN: env PATH= %clang -### --target=x86_64-linux-gnu -fsplit-stack %s \
// RUN:   -fuse-ld= -B%t/ld -ccc-install-dir %t/ld 2>&1 | FileCheck %s --check-prefix=WARN
// RUN: env PATH= %clang -### --target=aarch64-linux-gnu -fsplit-stack %s \
// RUN:   -fuse-ld= -B%t/ld -ccc-install-dir %t/ld 2>&1 | FileCheck %s --check-prefix=WARN
// RUN: env PATH= %clang -### -Werror --target=x86_64-linux-gnu -fsplit-stack %s \
// RUN:   -fuse-ld= -B%t/link -ccc-install-dir %t/link 2>&1 | FileCheck %s --check-prefix=LD

// WARN: warning: code compiled with '-fsplit-stack' can overflow the stack when it calls other code if it is linked with '{{.*}}/ld'; use lld instead [-Wsplit-stack-linker]
// WARN: "{{[^"]*}}/ld"

/// Clang cannot compile split-stack code for other targets, and lld does not
/// adjust that of GCC for all of them.

// RUN: env PATH= %clang -### -Werror --target=s390x-linux-gnu -fsplit-stack %t/a.o \
// RUN:   -fuse-ld= -B%t/ld -ccc-install-dir %t/ld 2>&1 | FileCheck %s --check-prefix=LD
