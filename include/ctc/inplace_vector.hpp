#ifndef CTC_INPLACE_VECTOR_HPP
#define CTC_INPLACE_VECTOR_HPP

#include "row.hpp"

namespace ctc {

namespace detail {
struct inplace_vector_kind;
template <class Self, class T, size_t N>
using inplace_vector_base =
    constructors<owned<row<inplace_vector_kind, Self, T, N, shape::line>, T>>;
} // namespace detail

/// std::inplace_vector, the vector of C++26 that has its elements inside
/// itself. Unlike ctc::vector it can say that there was no room.
CTC_EXPORT template <class T, size_t N>
struct inplace_vector
    : detail::inplace_vector_base<inplace_vector<T, N>, T, N> {
  using base = detail::inplace_vector_base<inplace_vector<T, N>, T, N>;
  using base::base;
  using base::operator=;

  inplace_vector() = default;
  /// A copy with another capacity.
  template <size_t M> constexpr inplace_vector<T, M> with_capacity() const {
    return {this->begin(), this->end()};
  }

  constexpr T &push_back(const T &value) { return this->emplace_back(value); }
  constexpr T &push_back(T &&value) {
    return this->emplace_back(static_cast<T &&>(value));
  }
  /// Makes an element behind the last one and points to it. If there is no
  /// room, nothing happens, and the pointer is null.
  template <class... Arguments>
  constexpr T *try_emplace_back(Arguments &&...arguments) {
    if (this->full()) {
      return nullptr;
    }
    this->emplace_back(static_cast<Arguments &&>(arguments)...);
    return this->end() - 1;
  }
  constexpr T *try_push_back(const T &value) { return try_emplace_back(value); }
  constexpr T *try_push_back(T &&value) {
    return try_emplace_back(static_cast<T &&>(value));
  }
  /// Takes elements from a range as long as there is room, and gives an
  /// iterator to the first one that is left.
  template <class Range> constexpr auto try_append_range(Range &&range) {
    return append_until_full_(range.begin(), range.end());
  }
  template <class U, size_t M> constexpr U *try_append_range(U (&range)[M]) {
    return append_until_full_(range, range + M);
  }
  /// The caller promises that there is room. ctc looks nevertheless.
  template <class... Arguments>
  constexpr T &unchecked_emplace_back(Arguments &&...arguments) {
    return this->emplace_back(static_cast<Arguments &&>(arguments)...);
  }
  constexpr T &unchecked_push_back(const T &value) {
    return this->emplace_back(value);
  }
  constexpr T &unchecked_push_back(T &&value) {
    return this->emplace_back(static_cast<T &&>(value));
  }

  template <class It, class End>
  constexpr It append_until_full_(It from, End upto) {
    for (; from != upto && !this->full(); ++from) {
      this->emplace_back(*from);
    }
    return from;
  }
};

} // namespace ctc

#endif
