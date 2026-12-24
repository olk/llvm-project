// A precompiled header does not match if it was built with a different setting
// of -fsplit-stack, because the option defines a macro.

// RUN: %clang_cc1 -triple x86_64-linux-gnu -emit-pch -o %t %s
// RUN: %clang_cc1 -triple x86_64-linux-gnu -include-pch %t -fsyntax-only %s
// RUN: not %clang_cc1 -triple x86_64-linux-gnu -fsplit-stack -include-pch %t -fsyntax-only %s 2>&1 | FileCheck %s

// CHECK: error: EnableSegmentedStacks was disabled in precompiled file '{{.*}}' but is currently enabled
