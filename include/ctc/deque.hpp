#ifndef CTC_DEQUE_HPP
#define CTC_DEQUE_HPP

#include "row.hpp"

namespace ctc {

namespace detail {
struct deque_kind;
template <class Self, class T, size_t N>
using deque_base =
    constructors<owned<row<deque_kind, Self, T, N, shape::ring>, T>>;
} // namespace detail

/// std::deque with room for N elements inside itself: a ring, in which both
/// ends move.
///
/// While compiling, elements that push_front() adds make the others move, so
/// that a deque is the same template argument whichever end its elements came
/// from. One that gave away elements at its front is another one until
/// ctc::shrunk().
CTC_EXPORT template <class T, size_t N>
struct deque : detail::deque_base<deque<T, N>, T, N> {
  using base = detail::deque_base<deque<T, N>, T, N>;
  using base::base;
  using base::operator=;

  deque() = default;
  template <class... Arguments>
  constexpr T &emplace_front(Arguments &&...arguments) {
    CTC_REQUIRE(this->size_ < N, "ctc: the container is full");
    // While compiling, the elements begin at the first place as long as nobody
    // takes one from the front.
    if (__builtin_is_constant_evaluated() && this->first_ == 0) {
      return *this->emplace(this->begin(),
                            static_cast<Arguments &&>(arguments)...);
    }
    const size_t place = this->wrapped_(this->first_ + N);
    detail::put(this->places_.items, place,
                static_cast<Arguments &&>(arguments)...);
    this->first_ = place;
    ++this->size_;
    return this->places_.items[place];
  }
  /// Takes the first element away. There has to be one.
  constexpr void pop_front() {
    CTC_REQUIRE(this->size_ > 0, "ctc: the container is empty");
    this->cut_front_(1);
  }
  /// From a deque with another capacity.
  template <size_t M, class = detail::when<(M != N)>>
  constexpr explicit deque(const deque<T, M> &other)
      : deque(other.begin(), other.end()) {}
  /// A copy with another capacity.
  template <size_t M> constexpr deque<T, M> with_capacity() const {
    return {this->begin(), this->end()};
  }
};

template <class T, class... More>
deque(T, More...) -> deque<T, 1 + sizeof...(More)>;

} // namespace ctc

#endif
