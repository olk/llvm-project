// RUN: %clang_cc1 -E -triple x86_64-linux-gnu %s | FileCheck %s --check-prefixes=YES,NOSIZE
// RUN: %clang_cc1 -E -triple i386-linux-gnu %s | FileCheck %s --check-prefixes=YES,NOSIZE
// RUN: %clang_cc1 -E -triple x86_64-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple i386-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE32
// RUN: %clang_cc1 -E -triple x86_64-linux-gnu -x c++ -ffiber-stack-size=20000 %s | FileCheck %s --check-prefixes=YES,SIZE
// RUN: %clang_cc1 -E -triple x86_64-linux-gnu -x c++ -fsanitize=safe-stack %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple x86_64-linux-gnu -x c++ -fsanitize=shadow-call-stack %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple x86_64-linux-gnux32 -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple x86_64-pc-windows-msvc -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple x86_64-apple-macosx11.0.0 %s | FileCheck %s --check-prefixes=YES,NOSIZE
// RUN: %clang_cc1 -E -triple x86_64-apple-macosx11.0.0 -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple x86_64-apple-darwin -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple i386-apple-macosx -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple x86_64-apple-ios14.0-simulator -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple x86_64-apple-ios14.0-macabi -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple arm64-apple-macosx11.0.0 %s | FileCheck %s --check-prefixes=YES,NOSIZE
// RUN: %clang_cc1 -E -triple arm64-apple-macosx11.0.0 -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple arm64e-apple-macosx11.0.0 -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple arm64-apple-macosx11.0.0 -target-feature -fp-armv8 -target-abi aapcs-soft -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple arm64-apple-ios14.0 -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple arm64_32-apple-watchos8.0 -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple riscv64-linux-gnu %s | FileCheck %s --check-prefixes=YES,NOSIZE
// RUN: %clang_cc1 -E -triple riscv64-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple riscv64-linux-gnu -target-abi lp64 -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple riscv64-linux-gnu -target-abi lp64f -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple riscv32-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple riscv64-linux-gnu -target-abi lp64e -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple riscv64-linux-gnu -target-feature +zimop -fcf-protection=return -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple loongarch64-linux-gnu %s | FileCheck %s --check-prefixes=YES,NOSIZE
// RUN: %clang_cc1 -E -triple loongarch64-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple loongarch64-linux-gnu -target-abi lp64s -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple loongarch64-linux-gnu -target-abi lp64f -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple loongarch32-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple s390x-linux-gnu %s | FileCheck %s --check-prefixes=YES,NOSIZE
// RUN: %clang_cc1 -E -triple s390x-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple s390x-ibm-zos -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple powerpc64le-linux-gnu %s | FileCheck %s --check-prefixes=YES,NOSIZE
// RUN: %clang_cc1 -E -triple powerpc64le-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=YES,SIZEPPC64
// RUN: %clang_cc1 -E -triple powerpc64-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=YES,SIZEPPC64
// RUN: %clang_cc1 -E -triple powerpc64-linux-gnu -x c++ -ffiber-stack-size=20000 %s | FileCheck %s --check-prefixes=YES,SIZE
// RUN: %clang_cc1 -E -triple powerpc-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple powerpc64-ibm-aix -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple powerpc-ibm-aix -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple powerpc64-unknown-lv2 -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple mipsel-linux-gnu %s | FileCheck %s --check-prefixes=YES,NOSIZE
// RUN: %clang_cc1 -E -triple mipsel-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE32
// RUN: %clang_cc1 -E -triple mips-linux-gnu -target-cpu mips32r6 -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE32
// RUN: %clang_cc1 -E -triple mips64-linux-gnu -target-abi o32 -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE32
// RUN: %clang_cc1 -E -triple mips64el-linux-gnuabi64 %s | FileCheck %s --check-prefixes=YES,NOSIZE
// RUN: %clang_cc1 -E -triple mips64el-linux-gnuabi64 -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple mips64-linux-gnuabi64 -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple mips64-linux-gnuabin32 -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple mips64el-linux-gnuabi64 -target-abi n32 -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple mipsel-linux-gnu -target-feature +mips16 -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple mipsel-linux-gnu -target-feature +micromips -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple mipsel-windows-gnu -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple sparc64-linux-gnu %s | FileCheck %s --check-prefixes=YES,NOSIZE
// RUN: %clang_cc1 -E -triple sparc64-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple sparc64-unknown-openbsd -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple sparcv9-sun-solaris2.11 -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64
// RUN: %clang_cc1 -E -triple sparc-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple sparc-linux-gnu -target-cpu v9 -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple sparcel-unknown-elf -x c++ %s | FileCheck %s --check-prefixes=NO,NOSIZE
// RUN: %clang_cc1 -E -triple aarch64-linux-gnu %s | FileCheck %s --check-prefixes=YES,NOSIZE
// RUN: %clang_cc1 -E -triple aarch64-linux-gnu -x c++ %s | FileCheck %s --check-prefixes=YES,SIZE64

// YES: builtins: 1 1 1
// NO: builtins: 0 0 0
builtins: __has_builtin(__builtin_fiber_init) __has_builtin(__builtin_fiber_switch) __has_builtin(__builtin_fiber_jump)

// YES: switch: 1
// NO: switch: __GCC_HAVE_FIBER_SWITCH
switch: __GCC_HAVE_FIBER_SWITCH

// NOSIZE: size: __GCC_FIBER_STACK_SIZE
// SIZE: size: 20000
// SIZE32: size: 65536
// SIZE64: size: 131072
// SIZEPPC64: size: 262144
size: __GCC_FIBER_STACK_SIZE
