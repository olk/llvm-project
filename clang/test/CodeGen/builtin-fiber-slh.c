// REQUIRES: x86-registered-target
// RUN: %clang_cc1 -triple x86_64-linux-gnu -mspeculative-load-hardening -emit-obj -o /dev/null -verify %s

// The back end reports that speculative load hardening cannot follow a switch.

void *resume(void *from, void *to, void *value) { // expected-error {{switch between fibers with speculative load hardening}}
  return __builtin_fiber_switch(from, to, value);
}
