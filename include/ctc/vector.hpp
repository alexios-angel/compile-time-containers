#ifndef CTC_VECTOR_HPP
#define CTC_VECTOR_HPP

#include "row.hpp"

namespace ctc {

namespace detail {
struct vector_kind;
template <class Self, class T, size_t N>
using vector_base =
    constructors<owned<row<vector_kind, Self, T, N, shape::line>, T>>;
} // namespace detail

/// std::vector with room for N elements inside itself.
CTC_EXPORT template <class T, size_t N>
struct vector : detail::vector_base<vector<T, N>, T, N> {
  using base = detail::vector_base<vector<T, N>, T, N>;
  using base::base;
  using base::operator=;
  vector() = default;
  /// From a vector with another capacity.
  template <size_t M, class = detail::when<(M != N)>>
  constexpr explicit vector(const vector<T, M> &other)
      : vector(other.begin(), other.end()) {}
  /// A copy with another capacity.
  template <size_t M> constexpr vector<T, M> with_capacity() const {
    return {this->begin(), this->end()};
  }
};

template <class T, class... More>
vector(T, More...) -> vector<T, 1 + sizeof...(More)>;

} // namespace ctc

#endif
