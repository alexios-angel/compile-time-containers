#ifndef CTC_ARRAY_HPP
#define CTC_ARRAY_HPP

#include "compare.hpp"
#include "iterator.hpp"

namespace ctc {

namespace detail {
template <class T, size_t N> struct array_memory {
  using type = T[N];
};
template <class T> struct array_memory<T, 0> {
  struct type {};
};
} // namespace detail

/// std::array, which is a template argument if its elements can be some. It has
/// no base and no constructor, so that it is made with braces: ctc::array<int,
/// 3>{1, 2, 3}.
CTC_EXPORT template <class T, size_t N> struct array {
  using value_type = T;
  using size_type = size_t;
  using difference_type = detail::ptrdiff_t;
  using reference = T &;
  using const_reference = const T &;
  using pointer = T *;
  using const_pointer = const T *;
  using iterator = T *;
  using const_iterator = const T *;
  using reverse_iterator = ctc::reverse_iterator<T *>;
  using const_reverse_iterator = ctc::reverse_iterator<const T *>;

  typename detail::array_memory<T, N>::type content{};

  static constexpr size_t size() noexcept { return N; }
  static constexpr size_t max_size() noexcept { return N; }
  [[nodiscard]] static constexpr bool empty() noexcept { return N == 0; }
  constexpr T *data() noexcept {
    if constexpr (N == 0) {
      return nullptr;
    } else {
      return content;
    }
  }
  constexpr const T *data() const noexcept {
    if constexpr (N == 0) {
      return nullptr;
    } else {
      return content;
    }
  }
  constexpr T *begin() noexcept { return data(); }
  constexpr const T *begin() const noexcept { return data(); }
  constexpr T *end() noexcept { return data() + N; }
  constexpr const T *end() const noexcept { return data() + N; }
  constexpr const T *cbegin() const noexcept { return begin(); }
  constexpr const T *cend() const noexcept { return end(); }
  constexpr reverse_iterator rbegin() noexcept {
    return reverse_iterator(end());
  }
  constexpr const_reverse_iterator rbegin() const noexcept {
    return const_reverse_iterator(end());
  }
  constexpr reverse_iterator rend() noexcept {
    return reverse_iterator(begin());
  }
  constexpr const_reverse_iterator rend() const noexcept {
    return const_reverse_iterator(begin());
  }
  constexpr const_reverse_iterator crbegin() const noexcept { return rbegin(); }
  constexpr const_reverse_iterator crend() const noexcept { return rend(); }

  constexpr T &operator[](size_t index) {
    CTC_REQUIRE(index < N, "ctc: there is no element with this index");
    return data()[index];
  }
  constexpr const T &operator[](size_t index) const {
    CTC_REQUIRE(index < N, "ctc: there is no element with this index");
    return data()[index];
  }
  constexpr T &at(size_t index) { return (*this)[index]; }
  constexpr const T &at(size_t index) const { return (*this)[index]; }
  constexpr T &front() { return (*this)[0]; }
  constexpr const T &front() const { return (*this)[0]; }
  constexpr T &back() { return (*this)[N - 1]; }
  constexpr const T &back() const { return (*this)[N - 1]; }

  constexpr void fill(const T &value) {
    for (T &element : *this) {
      element = value;
    }
  }
  constexpr void
  swap(array &other) noexcept(noexcept(detail::exchange(*this, other))) {
    detail::exchange(*this, other);
  }
  friend constexpr void swap(array &a, array &b) noexcept(noexcept(a.swap(b))) {
    a.swap(b);
  }
};

template <class T, class... More>
array(T, More...) -> array<T, 1 + sizeof...(More)>;

CTC_EXPORT template <size_t Index, class T, size_t N>
constexpr T &get(array<T, N> &from) {
  return from[Index];
}
CTC_EXPORT template <size_t Index, class T, size_t N>
constexpr const T &get(const array<T, N> &from) {
  return from[Index];
}

/// An array from one of the language.
CTC_EXPORT template <class T, size_t N>
constexpr array<detail::bare<T>, N> to_array(T (&from)[N]) {
  array<detail::bare<T>, N> made{};
  for (size_t i = 0; i < N; ++i) {
    made.content[i] = from[i];
  }
  return made;
}
CTC_EXPORT template <class T, size_t N>
constexpr array<detail::bare<T>, N> to_array(T (&&from)[N]) {
  array<detail::bare<T>, N> made{};
  for (size_t i = 0; i < N; ++i) {
    made.content[i] = static_cast<T &&>(from[i]);
  }
  return made;
}

CTC_EXPORT template <class T, size_t N>
constexpr bool operator==(const array<T, N> &a, const array<T, N> &b) {
  return detail::equal(a, b);
}
CTC_EXPORT template <class T, size_t N>
constexpr bool operator!=(const array<T, N> &a, const array<T, N> &b) {
  return !(a == b);
}
CTC_EXPORT template <class T, size_t N>
constexpr bool operator<(const array<T, N> &a, const array<T, N> &b) {
  return detail::less_than(a, b);
}
CTC_EXPORT template <class T, size_t N>
constexpr bool operator>(const array<T, N> &a, const array<T, N> &b) {
  return b < a;
}
CTC_EXPORT template <class T, size_t N>
constexpr bool operator<=(const array<T, N> &a, const array<T, N> &b) {
  return !(b < a);
}
CTC_EXPORT template <class T, size_t N>
constexpr bool operator>=(const array<T, N> &a, const array<T, N> &b) {
  return !(a < b);
}
#if CTC_STANDARD > 201703L
CTC_EXPORT template <class T, size_t N>
constexpr auto operator<=>(const array<T, N> &a, const array<T, N> &b)
    -> decltype(detail::three_way(a, b)) {
  return detail::three_way(a, b);
}
#endif

} // namespace ctc

#endif
