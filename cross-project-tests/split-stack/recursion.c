// The stack grows as far as a deep recursion needs, on the main thread and on a
// thread with a small stack.

// RUN: %if split-stack-x64 %{ %clang_x64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x64 %{ %clang_x64 -O2 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O0 %s -o %t && %t %}
// RUN: %if split-stack-x86 %{ %clang_x86 -O2 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O0 %s -o %t && %t %}
// RUN: %if split-stack-aarch64 %{ %clang_aarch64 -O2 %s -o %t && %t %}

#include "Inputs/split-stack.h"
#include <pthread.h>

// 20 MB in total, more than twice the usual limit of the main thread.
enum { Depth = 20000, FrameSize = 1000 };

NOINLINE static int recurse(int N) {
  char Buf[FrameSize];
  Buf[N % FrameSize] = (char)N;
  escape(Buf);
  int Result = N == 0 ? 0 : 1 + recurse(N - 1);
  return Result + (Buf[N % FrameSize] != (char)N);
}

static void *runThread(void *Arg) {
  CHECK(recurse(Depth) == Depth);
  return Arg;
}

int main(void) {
  CHECK(recurse(Depth) == Depth);

  pthread_t Thread;
  pthread_attr_t Attr;
  pthread_attr_init(&Attr);
  pthread_attr_setstacksize(&Attr, 64 * 1024);
  CHECK(pthread_create(&Thread, &Attr, runThread, 0) == 0);
  pthread_join(Thread, 0);
  return report();
}
