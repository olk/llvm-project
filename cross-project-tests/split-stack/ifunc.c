// A static program calls the resolvers of its ifuncs early. On AArch64, the
// thread pointer, which a stack check needs, is not set then.

// RUN: %if split-stack-x64 %{ %clang_x64 %s -o %t && %t %}
// RUN: %if split-stack-static-x64 %{ %clang_x64 -fuse-ld=lld -static %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 %s -o %t && %t %}
// RUN: %if split-stack-static-aarch64 %{ %clang_aarch64 -fuse-ld=lld -static %s -o %t && %t %}

#include "Inputs/split-stack.h"

static int addOne(int X) {
  char Buf[1000];
  escape(Buf);
  return X + 1;
}

static int (*resolve(void))(int) {
  char Buf[1000];
  escape(Buf);
  return addOne;
}

int ifunc(int X) __attribute__((ifunc("resolve")));

#ifdef __aarch64__
__attribute__((target_clones("default", "sve")))
#else
__attribute__((target_clones("default", "avx2")))
#endif
int clones(int X) {
  char Buf[1000];
  escape(Buf);
  return X + 2;
}

int main(void) {
  CHECK(ifunc(1) == 2);
  CHECK(clones(1) == 3);
  return report();
}
