// How two containers are compared: element by element.
#ifndef CTC_COMPARE_HPP
#define CTC_COMPARE_HPP

#include "base.hpp"

namespace ctc::detail {

/// Whether two rows of elements are the same.
template <class A, class B>
constexpr bool same_elements(A a, B b, size_t count) {
  for (; count > 0; --count) {
    if (!(*a == *b)) {
      return false;
    }
    ++a;
    ++b;
  }
  return true;
}
template <class T>
constexpr bool same_bytes(const T *a, const T *b, size_t count) {
  if (compares_as_bytes<T> && !__builtin_is_constant_evaluated()) {
    return __builtin_memcmp(a, b, count * sizeof(T)) == 0;
  }
  return same_elements(a, b, count);
}

template <class A, class B> constexpr bool equal(const A &a, const B &b) {
  if (a.size() != b.size()) {
    return false;
  }
  if constexpr (is_same<decltype(a.begin()), decltype(b.begin())> &&
                is_pointer<decltype(a.begin())>) {
    return same_bytes(a.begin(), b.begin(), a.size());
  } else {
    return same_elements(a.begin(), b.begin(), a.size());
  }
}

template <class A, class B> constexpr bool less_than(const A &a, const B &b) {
  auto other = b.begin();
  const auto upto = b.end();
  for (const auto &element : a) {
    if (other == upto || *other < element) {
      return false;
    }
    if (element < *other) {
      return true;
    }
    ++other;
  }
  return other != upto;
}

#if CTC_STANDARD >= 202002L
/// The elements decide what the result is, and <compare> has to be included for
/// it, as for every <=>.
template <class A, class B>
constexpr auto three_way(const A &a, const B &b)
    -> decltype(*a.begin() <=> *b.begin()) {
  using number =
      choose<sizeof(A) != 0, int,
             A>; // an int that the compiler doesn't look at before this is used
  auto other = b.begin();
  const auto upto = b.end();
  for (const auto &element : a) {
    if (other == upto) {
      return number(1) <=> number(0);
    }
    if (const auto order = element <=> *other; order != 0) {
      return order;
    }
    ++other;
  }
  return number(other == upto) <=> number(1);
}
#endif

} // namespace ctc::detail

#endif
