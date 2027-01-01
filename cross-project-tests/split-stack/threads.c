// The stack of a thread also grows if the definition of pthread_create is weak,
// as in a static C library or in the runtime of a sanitizer.

// RUN: %if split-stack-x64 %{ %clang_x64 -fuse-ld=lld %s -o %t && %t %}
// RUN: %if split-stack-static-x64 %{ %clang_x64 -fuse-ld=lld -static %s -o %t && %t %}

// RUN: %if split-stack-x64 %{ %clang_x64 -fno-split-stack -DINTERPOSER -c %s -o %t.o %}
// RUN: %if split-stack-x64 %{ %clang_x64 -fuse-ld=lld %s %t.o -o %t && %t %}

// RUN: %if split-stack-x86 %{ %clang_x86 -fuse-ld=lld %s -o %t && %t %}

// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -fuse-ld=lld %s -o %t && %t %}
// RUN: %if split-stack-static-aarch64 %{ %clang_aarch64 -fuse-ld=lld -static %s -o %t && %t %}

#ifdef INTERPOSER

#define _GNU_SOURCE
#include <dlfcn.h>
#include <pthread.h>

__attribute__((weak)) int pthread_create(pthread_t *Thread,
                                         const pthread_attr_t *Attr,
                                         void *(*Start)(void *), void *Arg) {
  int (*Real)(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
  *(void **)&Real = dlsym(RTLD_NEXT, "pthread_create");
  return Real(Thread, Attr, Start, Arg);
}

#else

#include "Inputs/split-stack.h"
#include <pthread.h>

NOINLINE static int recurse(int N) {
  char Buf[1000];
  escape(Buf);
  return N == 0 ? 0 : 1 + recurse(N - 1);
}

static void *runThread(void *Arg) {
  CHECK(recurse(1000) == 1000);
  return Arg;
}

int main(void) {
  pthread_t Thread;
  pthread_attr_t Attr;
  pthread_attr_init(&Attr);
  pthread_attr_setstacksize(&Attr, 64 * 1024);
  CHECK(pthread_create(&Thread, &Attr, runThread, 0) == 0);
  pthread_join(Thread, 0);
  return report();
}

#endif
