// What ctc takes from the standard library and from the compiler. All other
// headers of ctc include this one and nothing from outside.
#ifndef CTC_BASE_HPP
#define CTC_BASE_HPP

#ifdef _MSVC_LANG
#define CTC_STANDARD _MSVC_LANG
#elif defined(__GNUC__) && __GNUC__ < 10 && !defined(__clang__) &&             \
    __cplusplus > 201703L
#define CTC_STANDARD 201703L // GCC 9 with -std=c++2a has no <=> yet
#else
#define CTC_STANDARD __cplusplus
#endif

// Without a flag, Visual Studio and GCC 9 and 10 take C++14. One error says
// more than a hundred, so there is nothing else to read then.
#if CTC_STANDARD < 201703L
#error "ctc needs a newer C++: add -std=c++17, or /std:c++17 in Visual Studio"
#else

#ifdef CTC_IN_A_MODULE
#define CTC_EXPORT export
#else
#define CTC_EXPORT
#ifdef CTC_STD_HEADER
// Another header that declares what ctc uses of std: initializer_list and byte,
// in C++17 also the tags of iterators, and from C++26 on the placement form of
// operator new. tests/without-std/std.hpp is one.
#include CTC_STD_HEADER
#else
#include <cstddef> // std::byte
#include <initializer_list>
#if CTC_STANDARD <= 201703L
#include <numeric> // the smallest header with the tags of iterators; later standards do without them
#elif CTC_STANDARD > 202302L
#include <new>
#endif
#endif
#endif

// CTC_CONSTANT is a constant of any type as a template argument. Before C++20,
// it can only be a reference to one.
#if CTC_STANDARD > 201703L
#define CTC_CONSTEXPR_20 constexpr
#define CTC_CONSTANT auto
#else
#define CTC_CONSTEXPR_20
#define CTC_CONSTANT const auto &
#endif

#if defined(_MSC_VER) && !defined(__clang__)
extern "C" __declspec(noreturn) void __fastfail(unsigned int);
#define CTC_ABORT() __fastfail(7)
#define CTC_COLD __declspec(noinline)
#else
#define CTC_ABORT() __builtin_abort()
#define CTC_COLD __attribute__((cold, noinline))
#endif

// MSVC gives each empty base but the first one a byte of its own, if it isn't
// told that it can do without.
#ifdef _MSC_VER
#define CTC_EMPTY_BASES __declspec(empty_bases)
#else
#define CTC_EMPTY_BASES
#endif

// GCC knows this trait only under its old name.
#if defined(__clang__) || defined(_MSC_VER)
#define CTC_IS_TRIVIALLY_DESTRUCTIBLE(...)                                     \
  __is_trivially_destructible(__VA_ARGS__)
#else
#define CTC_IS_TRIVIALLY_DESTRUCTIBLE(...) __has_trivial_destructor(__VA_ARGS__)
#endif

// Clang moves memory in one step while compiling. GCC can only do it at run
// time, and MSVC has no such builtin.
#ifdef __clang__
#define CTC_CAN_MOVE_MEMORY() true
#elif defined(__GNUC__)
#define CTC_CAN_MOVE_MEMORY() !__builtin_is_constant_evaluated()
#endif
#ifdef CTC_CAN_MOVE_MEMORY
#define CTC_MOVE_MEMORY(to, from, bytes)                                       \
  static_cast<void>(__builtin_memmove(to, from, bytes))
#else
#define CTC_CAN_MOVE_MEMORY() false
#define CTC_MOVE_MEMORY(to, from, bytes) static_cast<void>(0)
#endif

// Where an element is made. Only the operator new of std works while compiling,
// and only since C++26. Before, ctc has its own one, so that nobody pays for
// another header.
#if CTC_STANDARD > 202302L
#define CTC_AT(...) static_cast<void *>(__VA_ARGS__)
#else
#define CTC_AT(...)                                                            \
  ::ctc::detail::here { __VA_ARGS__ }
#endif

/// A condition that the processor shall guess, so that it goes on without
/// waiting for the answer. Clang makes a branch of it if it is told so. GCC
/// does what is faster by itself, and is slower if it is told.
#ifdef __clang__
#define CTC_GUESSED(...) __builtin_expect((__VA_ARGS__), false)
#else
#define CTC_GUESSED(...) (__VA_ARGS__)
#endif

/// The number if the condition holds, and otherwise 0, without a branch: the
/// processor would guess an answer that nobody can foresee, and be wrong half
/// of the time. Clang has to be told so, which it can't take while compiling.
/// GCC makes a branch of a choice before version 16, but none of a product.
#ifdef __clang__
#define CTC_UNFORESEEN(holds, number)                                          \
  (__builtin_is_constant_evaluated()                                           \
       ? ((holds) ? (number) : 0)                                              \
       : (__builtin_unpredictable(holds) ? (number) : 0))
#else
#define CTC_UNFORESEEN(holds, number)                                          \
  (static_cast<::ctc::size_t>(holds) * (number))
#endif

/// Ends the program or the compilation if the caller broke a promise. It isn't
/// a function, because each call takes steps of its own while compiling. MSVC
/// shows the first line where it stops and nothing else, so the reason has to
/// be on that one.
#if defined(_MSC_VER) && !defined(__clang__)
#define CTC_REQUIRE(holds, otherwise)                                          \
  ((holds) ? static_cast<void>(0)                                              \
           : ::ctc::detail::precondition_violated(otherwise))
#else
#define CTC_REQUIRE(holds, otherwise)                                          \
  ((holds) ? static_cast<void>(0) : ::ctc::detail::demand(false, otherwise))
#endif

namespace ctc {

CTC_EXPORT using size_t = decltype(sizeof 0);

/// The orders and the equality that containers use by themselves. They compare
/// values of different types, too.
CTC_EXPORT struct less {
  using is_transparent = void;
  template <class A, class B>
  constexpr bool operator()(const A &a, const B &b) const {
    return a < b;
  }
};
/// What std::equal_to<> is.
CTC_EXPORT struct equal_to {
  using is_transparent = void;
  template <class A, class B>
  constexpr bool operator()(const A &a, const B &b) const {
    return a == b;
  }
};

CTC_EXPORT template <class First, class Second> struct pair;

namespace detail {

using ptrdiff_t =
    decltype(static_cast<char *>(nullptr) - static_cast<char *>(nullptr));

/// A place in memory where an element is made.
struct here {
  void *place;
};

/// Where a broken promise of the caller ends. The compiler can't work out a
/// call of a function that isn't constexpr, so while compiling this is an error
/// whose text shows the reason. At run time it aborts.
[[noreturn]] CTC_COLD inline void
precondition_violated(const char * /*reason*/) noexcept {
  CTC_ABORT();
}
/// Compilers show what a constexpr function was called with, but not what
/// another one was. So the reason is in the error, wherever the lines of the
/// code around it end.
constexpr void demand(bool holds, const char *otherwise) {
  if (!holds) {
    precondition_violated(otherwise);
  }
}

template <bool, class T = void> struct only_if {};
template <class T> struct only_if<true, T> {
  using type = T;
};
template <bool Condition, class T = void>
using when = typename only_if<Condition, T>::type;

template <bool, class A, class B> struct choice {
  using type = A;
};
template <class A, class B> struct choice<false, A, B> {
  using type = B;
};
template <bool Condition, class A, class B>
using choose = typename choice<Condition, A, B>::type;

template <class A, class B> inline constexpr bool is_same = false;
template <class A> inline constexpr bool is_same<A, A> = true;

template <class T> inline constexpr bool is_pointer = false;
template <class T> inline constexpr bool is_pointer<T *> = true;

template <class T> struct without_const {
  using type = T;
};
template <class T> struct without_const<const T> {
  using type = T;
};
template <class T> struct without_reference {
  using type = typename without_const<T>::type;
};
template <class T> struct without_reference<T &> : without_const<T> {};
template <class T> struct without_reference<T &&> : without_const<T> {};
/// A type without its reference and its const.
template <class T> using bare = typename without_reference<T>::type;

/// Some value of a type, for expressions that are never worked out.
template <class T> T &&some() noexcept;

/// Whether an element can be moved, and never throws then. It is asked for
/// every container, also when its elements can only stay where they are.
template <class T, class = void> inline constexpr bool can_move_quietly = false;
template <class T>
inline constexpr bool can_move_quietly<T, decltype(void(T(some<T>())))> =
    noexcept(T(some<T>()));

template <class T> constexpr bool accepts(const T & /*value*/) noexcept {
  return true;
}

template <class T>
constexpr void exchange(T &a,
                        T &b) noexcept(noexcept(T(static_cast<T &&>(a))) &&
                                       noexcept(a = static_cast<T &&>(b))) {
  T kept = static_cast<T &&>(a);
  a = static_cast<T &&>(b);
  b = static_cast<T &&>(kept);
}

constexpr size_t smaller_of(size_t a, size_t b) noexcept {
  return b < a ? b : a;
}
constexpr size_t larger_of(size_t a, size_t b) noexcept {
  return a < b ? b : a;
}

/// A type that can be read and moved on, which numbers can't.
template <class It, class = void> inline constexpr bool can_step = false;
template <class It>
inline constexpr bool can_step<It, decltype(void(*++some<It &>()))> = true;
template <class It> using only_iterators = when<can_step<It>>;

/// The addition to a pointer works with the types of whole numbers, and no
/// class is meant.
template <class T, class = void> inline constexpr bool is_whole_number = false;
template <class T>
inline constexpr bool is_whole_number<
    T, decltype(void(static_cast<char *>(nullptr) + some<T>()))> =
    !__is_class(T) && !__is_union(T) && !__is_enum(T);

/// Two values are equal exactly if their bytes are.
template <class T> inline constexpr bool compares_as_bytes = is_whole_number<T>;
template <class T> inline constexpr bool compares_as_bytes<T *> = true;

} // namespace detail

} // namespace ctc

#if CTC_STANDARD <= 202302L
inline void *operator new(ctc::size_t, ctc::detail::here where) noexcept {
  return where.place;
}
inline void operator delete(void *, ctc::detail::here) noexcept {}
#endif
#endif

#endif
