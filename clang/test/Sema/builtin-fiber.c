// RUN: %clang_cc1 -triple x86_64-linux-gnu -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple i386-unknown-freebsd -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple x86_64-linux-gnu -fsyntax-only -fsanitize=safe-stack -DNO_FIBERS -verify=safestack %s
// RUN: %clang_cc1 -triple x86_64-linux-gnu -fsyntax-only -fsanitize=shadow-call-stack -DNO_FIBERS -verify=scs %s
// RUN: %clang_cc1 -triple x86_64-linux-gnux32 -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple x86_64-pc-windows-msvc -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple x86_64-apple-macosx11.0.0 -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple i386-apple-macosx -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple x86_64-apple-ios14.0-simulator -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple x86_64-apple-ios14.0-macabi -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple arm64-apple-macosx11.0.0 -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple arm64e-apple-macosx11.0.0 -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple arm64-apple-ios14.0 -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple riscv64-linux-gnu -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple riscv32-linux-gnu -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple riscv64-linux-gnu -target-abi lp64e -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple riscv64-linux-gnu -target-feature +zimop -fcf-protection=return -fsyntax-only -DNO_FIBERS -verify=cfp %s
// RUN: %clang_cc1 -triple loongarch64-linux-gnu -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple loongarch64-linux-gnu -target-abi lp64s -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple loongarch32-linux-gnu -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple s390x-linux-gnu -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple s390x-ibm-zos -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple powerpc64le-linux-gnu -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple powerpc64-linux-gnu -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple powerpc-linux-gnu -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple powerpc64-ibm-aix -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple powerpc-ibm-aix -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple powerpc64-unknown-lv2 -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple mipsel-linux-gnu -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple mips64-linux-gnuabi64 -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple mips64-linux-gnuabin32 -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple mipsel-linux-gnu -target-feature +mips16 -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple mipsel-linux-gnu -target-feature +micromips -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple mipsel-windows-gnu -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple sparc64-linux-gnu -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple sparc-linux-gnu -fsyntax-only -DNO_FIBERS -verify=target %s
// RUN: %clang_cc1 -triple aarch64-linux-gnu -fsyntax-only -verify %s

void entry(void *, void *);

void init(void *state, char *top) {
  __builtin_fiber_init(state, top, entry); // #init
  // safestack-error@#init {{builtin cannot be used with '-fsanitize=safe-stack'}}
  // scs-error@#init {{builtin cannot be used with '-fsanitize=shadow-call-stack'}}
  // target-error@#init {{builtin is not supported on this target}}
  // cfp-error@#init {{builtin cannot be used with '-fcf-protection=return'}}
}

void *resume(void *from, void *to, void *value) {
  return __builtin_fiber_switch(from, to, value); // #switch
  // safestack-error@#switch {{builtin cannot be used with '-fsanitize=safe-stack'}}
  // scs-error@#switch {{builtin cannot be used with '-fsanitize=shadow-call-stack'}}
  // target-error@#switch {{builtin is not supported on this target}}
  // cfp-error@#switch {{builtin cannot be used with '-fcf-protection=return'}}
}

// The builtin does not return.
_Noreturn void finish(void *to, void *value) {
  __builtin_fiber_jump(to, value); // #jump
  // safestack-error@#jump {{builtin cannot be used with '-fsanitize=safe-stack'}}
  // scs-error@#jump {{builtin cannot be used with '-fsanitize=shadow-call-stack'}}
  // target-error@#jump {{builtin is not supported on this target}}
  // cfp-error@#jump {{builtin cannot be used with '-fcf-protection=return'}}
}

#ifndef NO_FIBERS
void types(void *state, void *top, int n) {
  _Static_assert(__builtin_types_compatible_p(
      __typeof__(__builtin_fiber_switch(state, state, 0)), void *), "");
  _Static_assert(__builtin_types_compatible_p(
      __typeof__(__builtin_fiber_init(state, top, entry)), void), "");

  __builtin_fiber_init(state, top);              // expected-error {{too few arguments to function call, expected 3, have 2}}
  __builtin_fiber_init(state, top, entry, 0);    // expected-error {{too many arguments to function call, expected 3, have 4}}
  __builtin_fiber_init(n, top, entry);           // expected-error {{incompatible integer to pointer conversion passing 'int' to parameter of type 'void *'}}
  __builtin_fiber_init(state, n, entry);         // expected-error {{incompatible integer to pointer conversion passing 'int' to parameter of type 'void *'}}
  __builtin_fiber_init(state, top, types);       // expected-error {{incompatible function pointer types passing 'void (void *, void *, int)' to parameter of type 'void (*)(void *, void *)'}}
  __builtin_fiber_switch(state, top);            // expected-error {{too few arguments to function call, expected 3, have 2}}
  __builtin_fiber_jump(state, n);                // expected-error {{incompatible integer to pointer conversion passing 'int' to parameter of type 'void *'}}
}
#endif
