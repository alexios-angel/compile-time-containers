// The parts of iterators: the operators that follow from others, and iterators
// that go backwards.
#ifndef CTC_ITERATOR_HPP
#define CTC_ITERATOR_HPP

#include "base.hpp"

namespace ctc {

namespace detail {

// std works out the category of an iterator from what it can do, but only since
// C++20. Before, it has to be told.
#if CTC_STANDARD > 201703L
struct one_way {};
struct counted_way {};
struct two_ways {};
struct any_way {};
#else
struct one_way {
  using iterator_category = std::forward_iterator_tag;
};
struct counted_way : one_way {};
struct two_ways {
  using iterator_category = std::bidirectional_iterator_tag;
};
struct any_way {
  using iterator_category = std::random_access_iterator_tag;
};
#endif

/// The other operators of an iterator that has ++, -- and ==.
template <class Self, class Category = two_ways> struct steps : Category {
  friend constexpr Self operator++(Self &it, int) {
    Self before = it;
    ++it;
    return before;
  }
  friend constexpr Self operator--(Self &it, int) {
    Self before = it;
    --it;
    return before;
  }
  friend constexpr bool operator!=(const Self &a, const Self &b) {
    return !(a == b);
  }
};

/// The other operators of an iterator that has +=, * and the distance to
/// another one as well.
template <class Self> struct jumps : steps<Self, any_way> {
  friend constexpr Self &operator-=(Self &it, ptrdiff_t by) {
    return it += -by;
  }
  friend constexpr Self operator+(Self it, ptrdiff_t by) { return it += by; }
  friend constexpr Self operator+(ptrdiff_t by, Self it) { return it += by; }
  friend constexpr Self operator-(Self it, ptrdiff_t by) { return it += -by; }
  friend constexpr bool operator<(const Self &a, const Self &b) {
    return a - b < 0;
  }
  friend constexpr bool operator>(const Self &a, const Self &b) {
    return a - b > 0;
  }
  friend constexpr bool operator<=(const Self &a, const Self &b) {
    return a - b <= 0;
  }
  friend constexpr bool operator>=(const Self &a, const Self &b) {
    return a - b >= 0;
  }
  constexpr decltype(auto) operator[](ptrdiff_t by) const {
    return *(static_cast<const Self &>(*this) + by);
  }
};

template <class It, class = void> inline constexpr bool can_jump = false;
template <class It>
inline constexpr bool can_jump<It, decltype(void(some<It &>() += 1))> = true;

template <class It> struct value_behind {
  using type = typename It::value_type;
  using pointer = typename It::pointer;
};
template <class T> struct value_behind<T *> {
  using type = typename without_const<T>::type;
  using pointer = T *;
};

} // namespace detail

/// Goes the other way as the iterator that it is made from, and stands in front
/// of its element.
CTC_EXPORT template <class It>
struct reverse_iterator
    : detail::choose<detail::can_jump<It>, detail::jumps<reverse_iterator<It>>,
                     detail::steps<reverse_iterator<It>>> {
  using iterator_type = It;
  using value_type = typename detail::value_behind<It>::type;
  using difference_type = detail::ptrdiff_t;
  using reference = decltype(*detail::some<const It &>());
  using pointer = typename detail::value_behind<It>::pointer;

  It current{};

  constexpr reverse_iterator() = default;
  constexpr explicit reverse_iterator(It it) : current(it) {}
  template <class Other,
            class = detail::when<__is_constructible(It, const Other &) &&
                                 !detail::is_same<It, Other>>>
  constexpr reverse_iterator(const reverse_iterator<Other> &other)
      : current(other.current) {}

  constexpr It base() const { return current; }
  constexpr reference operator*() const {
    It it = current;
    return *--it;
  }
  constexpr pointer operator->() const {
    It it = current;
    --it;
    if constexpr (detail::is_same<It, pointer>) {
      return it;
    } else {
      return it.operator->();
    }
  }
  constexpr reverse_iterator &operator++() {
    --current;
    return *this;
  }
  constexpr reverse_iterator &operator--() {
    ++current;
    return *this;
  }
  template <class Same = It>
  constexpr auto operator+=(difference_type by)
      -> decltype(detail::some<Same &>() += by, *this) {
    current += -by;
    return *this;
  }
  friend constexpr bool operator==(const reverse_iterator &a,
                                   const reverse_iterator &b) {
    return a.current == b.current;
  }
  friend constexpr auto operator-(const reverse_iterator &a,
                                  const reverse_iterator &b) {
    return b.current - a.current;
  }
};

} // namespace ctc

#endif
