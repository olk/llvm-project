//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context

// REQUIRES: target={{(aarch64-.*linux.*|arm64-apple-macosx.*)}}
// This sanitizer does not see what the assembly code writes.
// UNSUPPORTED: msan

// <experimental/fiber_context>

// A function that uses the register array ZA of SME does not save it before it calls another function, but only stores
// in TPIDR2_EL0 where that can be done. A switch between fibers has to save ZA then, because the next fiber can use it,
// too. The program is not compiled for SME, but looks for it at run time. Without SME, nothing is tested.

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <experimental/fiber_context>
#include <utility>

#ifdef __APPLE__
#  include <sys/sysctl.h>

bool has_sme() {
  int value        = 0;
  std::size_t size = sizeof(value);
  return sysctlbyname("hw.optional.arm.FEAT_SME", &value, &size, nullptr, 0) == 0 && value != 0;
}
#else
#  include <sys/auxv.h>

// Here, the compiler calls this function before a switch. libgcc has it since GCC 14.
extern "C" [[gnu::weak]] void __arm_za_disable();

bool has_sme() { return (getauxval(AT_HWCAP2) & (1 << 23)) != 0 && __arm_za_disable != nullptr; }
#endif

using std::experimental::fiber_context;

constexpr std::size_t max_vector_length = 256;

// What TPIDR2_EL0 points to
struct lazy_save {
  unsigned char* buffer;
  std::uint64_t slices;
};

[[gnu::target("+sme"), gnu::noinline]] std::size_t vector_length() {
  std::size_t result;
  asm("rdsvl %0, #1" : "=r"(result));
  return result;
}

[[gnu::target("+sme"), gnu::noinline]] void load_za(const unsigned char* data) {
  const std::size_t length = vector_length();
  asm volatile("smstart za" : : : "memory");
  for (std::uint32_t slice = 0; slice != length; ++slice)
    asm volatile("ldr za[%w0, 0], [%1]" : : "Ucj"(slice), "r"(data + slice * length) : "memory");
}

[[gnu::target("+sme"), gnu::noinline]] void store_za(unsigned char* data) {
  const std::size_t length = vector_length();
  for (std::uint32_t slice = 0; slice != length; ++slice)
    asm volatile("str za[%w0, 0], [%1]" : : "Ucj"(slice), "r"(data + slice * length) : "memory");
  asm volatile("smstop za" : : : "memory");
}

[[gnu::target("+sme"), gnu::noinline]] void set_lazy_save(const lazy_save* save) {
  asm volatile("msr TPIDR2_EL0, %0" : : "r"(save) : "memory");
}

[[gnu::target("+sme"), gnu::noinline]] bool is_saved() {
  const lazy_save* save;
  asm volatile("mrs %0, TPIDR2_EL0" : "=r"(save));
  return save == nullptr;
}

struct contents {
  unsigned char expected[max_vector_length * max_vector_length];
  unsigned char buffer[max_vector_length * max_vector_length];
  unsigned char actual[max_vector_length * max_vector_length];
};

// Resumes a fiber with a value in ZA, like a function that the compiler has compiled for SME, and checks ZA afterwards.
fiber_context resume_with_za(fiber_context fiber, contents& za, int seed) {
  const std::size_t length = vector_length();
  const std::size_t size   = length * length;
  assert(length <= max_vector_length);
  for (std::size_t i = 0; i != size; ++i)
    za.expected[i] = static_cast<unsigned char>(seed + 7 * i + i / length);
  load_za(za.expected);
  const lazy_save save = {za.buffer, length};
  set_lazy_save(&save);

  fiber = std::move(fiber).resume();

  if (is_saved())
    load_za(za.buffer);
  set_lazy_save(nullptr);
  store_za(za.actual);
  assert(std::memcmp(za.actual, za.expected, size) == 0);
  return fiber;
}

contents main_contents;
contents fiber_contents;

int main(int, char**) {
  if (!has_sme())
    return 0;

  bool ended = false;
  fiber_context fiber([&](fiber_context&& caller) {
    for (int i = 0; i != 3; ++i)
      caller = resume_with_za(std::move(caller), fiber_contents, 100 + i);
    ended = true;
    return std::move(caller);
  });
  for (int i = 0; i != 4; ++i)
    fiber = resume_with_za(std::move(fiber), main_contents, i);
  assert(ended && fiber.empty());

  return 0;
}
