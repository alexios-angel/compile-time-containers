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
  if constexpr (compares_as_bytes<T>) {
    if (!__builtin_is_constant_evaluated()) {
      // An empty view may be a null pointer, and memcmp() must not get one.
      return count == 0 || __builtin_memcmp(a, b, count * sizeof(T)) == 0;
    }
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
  auto one = a.begin();
  for (size_t both = a.size() < b.size() ? a.size() : b.size(); both > 0;
       --both) {
    if (*one < *other) {
      return true;
    }
    if (*other < *one) {
      return false;
    }
    ++one;
    ++other;
  }
  return a.size() < b.size();
}

#if CTC_STANDARD > 201703L
/// The elements decide what the result is, and <compare> has to be included for
/// it, as for every <=>.
template <class A, class B>
constexpr auto three_way(const A &a, const B &b)
    -> decltype(*a.begin() <=> *b.begin()) {
  auto other = b.begin();
  auto one = a.begin();
  for (size_t both = a.size() < b.size() ? a.size() : b.size(); both > 0;
       --both) {
    if (const auto order = *one <=> *other; order != 0) {
      return order;
    }
    ++one;
    ++other;
  }
  return a.size() <=> b.size();
}
#endif

} // namespace ctc::detail

#endif
