#ifndef CTC_PAIR_HPP
#define CTC_PAIR_HPP

#include "storage.hpp"

namespace ctc {

namespace detail {
template <class T> inline constexpr bool is_reference = false;
template <class T> inline constexpr bool is_reference<T &> = true;
} // namespace detail

/// std::pair as an aggregate, so that it can be a template argument and be
/// taken apart without <tuple>.
CTC_EXPORT template <class First, class Second> struct pair {
  using first_type = First;
  using second_type = Second;

  First first{};
  Second second{};

  /// To a pair of other types. A pair of references would be left alone with
  /// them when this one dies.
  template <class A, class B,
            class = detail::when<
                !detail::is_reference<A> && !detail::is_reference<B> &&
                !(detail::is_same<A, First> && detail::is_same<B, Second>) &&
                __is_constructible(A, const First &) &&
                __is_constructible(B, const Second &)>>
  constexpr operator pair<A, B>() const {
    return {static_cast<A>(first), static_cast<B>(second)};
  }

  constexpr void
  swap(pair &other) noexcept(noexcept(detail::exchange(*this, other))) {
    detail::exchange(*this, other);
  }
  friend constexpr void swap(pair &a, pair &b) noexcept(noexcept(a.swap(b))) {
    a.swap(b);
  }
};

template <class First, class Second> pair(First, Second) -> pair<First, Second>;

namespace detail {
/// If there is no gap beside its parts.
template <class A, class B>
inline constexpr bool compares_as_bytes<pair<A, B>> =
    compares_as_bytes<A> && compares_as_bytes<B> &&
    sizeof(pair<A, B>) == sizeof(A) + sizeof(B);
} // namespace detail

/// A pair whose types are those of the arguments.
CTC_EXPORT template <class First, class Second>
constexpr pair<First, Second> make_pair(First first, Second second) {
  return {static_cast<First &&>(first), static_cast<Second &&>(second)};
}

CTC_EXPORT template <size_t Index, class First, class Second>
constexpr auto &get(pair<First, Second> &from) {
  static_assert(Index < 2, "ctc: a pair has two parts");
  if constexpr (Index == 0) {
    return from.first;
  } else {
    return from.second;
  }
}
CTC_EXPORT template <size_t Index, class First, class Second>
constexpr const auto &get(const pair<First, Second> &from) {
  static_assert(Index < 2, "ctc: a pair has two parts");
  if constexpr (Index == 0) {
    return from.first;
  } else {
    return from.second;
  }
}
CTC_EXPORT template <class T, class First, class Second>
constexpr T &get(pair<First, Second> &from) {
  return get<detail::is_same<T, First> ? 0 : 1>(from);
}
CTC_EXPORT template <class T, class First, class Second>
constexpr const T &get(const pair<First, Second> &from) {
  return get<detail::is_same<T, First> ? 0 : 1>(from);
}

CTC_EXPORT template <class A, class B, class C, class D>
constexpr bool operator==(const pair<A, B> &a, const pair<C, D> &b) {
  return a.first == b.first && a.second == b.second;
}
CTC_EXPORT template <class A, class B, class C, class D>
constexpr bool operator!=(const pair<A, B> &a, const pair<C, D> &b) {
  return !(a == b);
}
CTC_EXPORT template <class A, class B, class C, class D>
constexpr bool operator<(const pair<A, B> &a, const pair<C, D> &b) {
  return a.first < b.first || (!(b.first < a.first) && a.second < b.second);
}
CTC_EXPORT template <class A, class B, class C, class D>
constexpr bool operator>(const pair<A, B> &a, const pair<C, D> &b) {
  return b < a;
}
CTC_EXPORT template <class A, class B, class C, class D>
constexpr bool operator<=(const pair<A, B> &a, const pair<C, D> &b) {
  return !(b < a);
}
CTC_EXPORT template <class A, class B, class C, class D>
constexpr bool operator>=(const pair<A, B> &a, const pair<C, D> &b) {
  return !(a < b);
}
#if CTC_STANDARD > 201703L
CTC_EXPORT template <class A, class B, class C, class D>
constexpr auto operator<=>(const pair<A, B> &a, const pair<C, D> &b)
    -> decltype(true ? a.first <=> b.first : a.second <=> b.second) {
  if (const auto order = a.first <=> b.first; order != 0) {
    return order;
  }
  return a.second <=> b.second;
}
#endif

} // namespace ctc

#endif
