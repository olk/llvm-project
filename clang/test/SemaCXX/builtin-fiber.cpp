// RUN: %clang_cc1 -triple x86_64-linux-gnu -std=c++20 -fsyntax-only -verify %s

struct State {
  void *words[6];
};

template <typename T>
struct Fiber {
  State state;

  static void entry(void *, void *) noexcept;

  void prepare(T *top) {
    __builtin_fiber_init(&state, top, &entry);
    __builtin_fiber_init(&state, top, [](void *, void *) {});
    __builtin_fiber_init(&state, top, [](T *) {}); // #mismatch expected-note {{candidate function}}
  }

  void *resume(T value) {
    return __builtin_fiber_switch(&state, &state, value); // #value
  }

  [[noreturn]] void finish() { __builtin_fiber_jump(&state, nullptr); }
};

template struct Fiber<void *>;
// expected-error@#mismatch {{no viable conversion from '(lambda at}}
// expected-note@-2 {{in instantiation of member function 'Fiber<void *>::prepare' requested here}}

int f(int n) {
  Fiber<int> fiber;
  fiber.resume(n); // expected-note {{in instantiation of member function 'Fiber<int>::resume' requested here}}
  // expected-error@#value {{cannot initialize a parameter of type 'void *' with an lvalue of type 'int'}}

  static_assert(noexcept(__builtin_fiber_switch(nullptr, nullptr, nullptr)));
  // No warning about a missing return statement.
  __builtin_fiber_jump(&fiber.state, nullptr);
}
