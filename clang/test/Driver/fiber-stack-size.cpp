// RUN: %clang -### --target=x86_64-linux-gnu -c %s 2>&1 | FileCheck %s --check-prefix=NONE
// RUN: %clang -### --target=x86_64-linux-gnu -ffiber-stack-size=16384 -c %s 2>&1 | FileCheck %s --check-prefix=MIN
// RUN: %clang -### --target=x86_64-linux-gnu -ffiber-stack-size=1 -ffiber-stack-size=0x40000000 -c %s 2>&1 | FileCheck %s --check-prefix=MAX
// RUN: not %clang -### --target=x86_64-linux-gnu -ffiber-stack-size=16383 -c %s 2>&1 | FileCheck %s --check-prefix=ERROR -DVALUE=16383
// RUN: not %clang -### --target=x86_64-linux-gnu -ffiber-stack-size=1073741825 -c %s 2>&1 | FileCheck %s --check-prefix=ERROR -DVALUE=1073741825
// RUN: not %clang -### --target=x86_64-linux-gnu -ffiber-stack-size=4294983680 -c %s 2>&1 | FileCheck %s --check-prefix=ERROR -DVALUE=4294983680
// RUN: not %clang -### --target=x86_64-linux-gnu -ffiber-stack-size=64x -c %s 2>&1 | FileCheck %s --check-prefix=ERROR -DVALUE=64x
// RUN: not %clang -### --target=x86_64-linux-gnu -ffiber-stack-size= -c %s 2>&1 | FileCheck %s --check-prefix=ERROR -DVALUE=

// NONE-NOT: -ffiber-stack-size
// MIN: "-cc1"{{.*}} "-ffiber-stack-size=16384"
// MAX: "-cc1"{{.*}} "-ffiber-stack-size=0x40000000"
// ERROR: error: invalid integral value '[[VALUE]]' in '-ffiber-stack-size=[[VALUE]]'
