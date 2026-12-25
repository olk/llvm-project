//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-fiber-context

// <experimental/fiber_context>

// class fiber_context;

#include <concepts>
#include <cstddef>
#include <experimental/fiber_context>
#include <functional>
#include <span>
#include <type_traits>
#include <utility>

#ifndef __cpp_lib_experimental_fiber_context
#  error "__cpp_lib_experimental_fiber_context should be defined"
#elif __cpp_lib_experimental_fiber_context < 202607L
#  error "__cpp_lib_experimental_fiber_context should be at least 202607L"
#endif

using std::experimental::fiber_context;
using Stack   = std::span<std::byte>;
using Entry   = fiber_context (*)(fiber_context&&);
using Deleter = void (*)(Stack);

static_assert(std::is_class_v<fiber_context>);
static_assert(std::is_nothrow_default_constructible_v<fiber_context>);
static_assert(std::is_nothrow_destructible_v<fiber_context>);

// A fiber_context can be moved, but not copied. The constructor from an entry function does not accept one either.
static_assert(std::is_nothrow_move_constructible_v<fiber_context>);
static_assert(std::is_nothrow_move_assignable_v<fiber_context>);
static_assert(!std::is_copy_constructible_v<fiber_context>);
static_assert(!std::is_copy_assignable_v<fiber_context>);
static_assert(!std::is_constructible_v<fiber_context, fiber_context&>);
static_assert(!std::is_constructible_v<fiber_context, const fiber_context>);

// The constructors are explicit.
static_assert(std::is_constructible_v<fiber_context, Entry>);
static_assert(!std::is_convertible_v<Entry, fiber_context>);
static_assert(std::is_constructible_v<fiber_context, Entry, Stack, Deleter>);

template <class T>
concept can_resume_it = requires(T&& fiber) {
  { std::forward<T>(fiber).resume() } -> std::same_as<fiber_context>;
};
static_assert(can_resume_it<fiber_context>);
static_assert(!can_resume_it<fiber_context&>);
static_assert(!can_resume_it<const fiber_context>);

template <class T>
concept can_resume_with_it = requires(T&& fiber) {
  { std::forward<T>(fiber).resume_with(std::identity()) } -> std::same_as<fiber_context>;
};
static_assert(can_resume_with_it<fiber_context>);
static_assert(!can_resume_with_it<fiber_context&>);
static_assert(!can_resume_with_it<const fiber_context>);

// The observers can be used with a constant object.
template <class T>
concept has_observers = requires(T& fiber) {
  { fiber.can_resume() } noexcept -> std::same_as<bool>;
  { fiber.empty() } noexcept -> std::same_as<bool>;
  { fiber.operator bool() } noexcept -> std::same_as<bool>;
};
static_assert(has_observers<const fiber_context>);
static_assert(std::is_constructible_v<bool, const fiber_context&>);
static_assert(!std::is_convertible_v<fiber_context, bool>);

template <class T>
concept has_member_swap = requires(T& lhs, T& rhs) {
  { lhs.swap(rhs) } noexcept -> std::same_as<void>;
};
static_assert(has_member_swap<fiber_context>);
static_assert(std::is_nothrow_swappable_v<fiber_context>);

static_assert(!std::equality_comparable<fiber_context>);
