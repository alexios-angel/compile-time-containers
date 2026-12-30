// What all containers have, written once: the names of their types, the members
// and functions that follow from others, and the comparisons.
//
// Members that end with an underscore belong to ctc itself. They are public,
// because only a class without private members can be a template argument.
#ifndef CTC_CONTAINER_HPP
#define CTC_CONTAINER_HPP

#include "compare.hpp"
#include "iterator.hpp"
#include "storage.hpp"

namespace ctc {

namespace detail {

/// The base of everything that can be compared element by element. Kind is a
/// name that containers share which can be compared with each other, whatever
/// their capacities are, and Self is the container itself.
template <class Kind, class Self> struct comparable {
  /// What is compared: the container, or another one that it is made of. A
  /// container without an order deletes this one, and has a same_as_() of its
  /// own.
  constexpr const Self &compared_() const noexcept {
    return static_cast<const Self &>(*this);
  }
  template <class Other> constexpr bool same_as_(const Other &other) const {
    return equal(static_cast<const Self &>(*this).compared_(),
                 other.compared_());
  }
};

/// The base of every container.
template <class Kind, class Self, class T, class It, class ConstIt = It>
struct container : comparable<Kind, Self> {
  using value_type = T;
  using size_type = size_t;
  using difference_type = ptrdiff_t;
  using reference = T &;
  using const_reference = const T &;
  using pointer = T *;
  using const_pointer = const T *;
  using iterator = It;
  using const_iterator = ConstIt;
  static constexpr bool moves_quietly = noexcept(T(some<T>()));

  [[nodiscard]] constexpr bool empty() const noexcept {
    return me().begin() == me().end();
  }
  /// Whether there is no room for another element.
  [[nodiscard]] constexpr bool full() const noexcept {
    return me().size() == Self::capacity();
  }
  static constexpr size_t max_size() noexcept { return Self::capacity(); }
  constexpr ConstIt cbegin() const noexcept { return me().begin(); }
  constexpr ConstIt cend() const noexcept { return me().end(); }
  constexpr void swap(Self &other) noexcept(moves_quietly) {
    exchange(me(), other);
  }

protected:
  constexpr Self &me() noexcept { return static_cast<Self &>(*this); }
  constexpr const Self &me() const noexcept {
    return static_cast<const Self &>(*this);
  }
};

/// A container that can be walked backwards.
template <class Kind, class Self, class T, class It, class ConstIt = It>
struct reversible : container<Kind, Self, T, It, ConstIt> {
  using reverse_iterator = ctc::reverse_iterator<It>;
  using const_reverse_iterator = ctc::reverse_iterator<ConstIt>;

  constexpr reverse_iterator rbegin() noexcept {
    return reverse_iterator(this->me().end());
  }
  constexpr const_reverse_iterator rbegin() const noexcept {
    return const_reverse_iterator(this->me().end());
  }
  constexpr reverse_iterator rend() noexcept {
    return reverse_iterator(this->me().begin());
  }
  constexpr const_reverse_iterator rend() const noexcept {
    return const_reverse_iterator(this->me().begin());
  }
  constexpr const_reverse_iterator crbegin() const noexcept { return rbegin(); }
  constexpr const_reverse_iterator crend() const noexcept { return rend(); }
};

CTC_EXPORT template <class Kind, class A, class B>
constexpr bool operator==(const comparable<Kind, A> &a,
                          const comparable<Kind, B> &b) {
  return static_cast<const A &>(a).same_as_(static_cast<const B &>(b));
}
CTC_EXPORT template <class Kind, class A, class B>
constexpr bool operator!=(const comparable<Kind, A> &a,
                          const comparable<Kind, B> &b) {
  return !(a == b);
}
CTC_EXPORT template <class Kind, class A, class B>
constexpr auto operator<(const comparable<Kind, A> &a,
                         const comparable<Kind, B> &b)
    -> decltype(less_than(static_cast<const A &>(a).compared_(),
                          static_cast<const B &>(b).compared_())) {
  return less_than(static_cast<const A &>(a).compared_(),
                   static_cast<const B &>(b).compared_());
}
CTC_EXPORT template <class Kind, class A, class B>
constexpr auto operator>(const comparable<Kind, A> &a,
                         const comparable<Kind, B> &b) -> decltype(b < a) {
  return b < a;
}
CTC_EXPORT template <class Kind, class A, class B>
constexpr auto operator<=(const comparable<Kind, A> &a,
                          const comparable<Kind, B> &b) -> decltype(b < a) {
  return !(b < a);
}
CTC_EXPORT template <class Kind, class A, class B>
constexpr auto operator>=(const comparable<Kind, A> &a,
                          const comparable<Kind, B> &b) -> decltype(a < b) {
  return !(a < b);
}
#if CTC_STANDARD >= 202002L
CTC_EXPORT template <class Kind, class A, class B>
constexpr auto operator<=>(const comparable<Kind, A> &a,
                           const comparable<Kind, B> &b)
    -> decltype(three_way(static_cast<const A &>(a).compared_(),
                          static_cast<const B &>(b).compared_())) {
  return three_way(static_cast<const A &>(a).compared_(),
                   static_cast<const B &>(b).compared_());
}
#endif

/// Whether something says that a range follows: std::from_range or the one of
/// ctc.
template <class Tag>
inline constexpr bool is_range_tag = __is_empty(Tag) && !can_step<Tag>;

} // namespace detail

CTC_EXPORT template <class Kind, class Self>
constexpr void
swap(detail::comparable<Kind, Self> &a,
     detail::comparable<Kind, Self> &b) noexcept(Self::moves_quietly) {
  static_cast<Self &>(a).swap(static_cast<Self &>(b));
}

/// As the first argument of a constructor: the elements of the second one are
/// taken.
CTC_EXPORT struct from_range_t {
  explicit from_range_t() = default;
};
CTC_EXPORT inline constexpr from_range_t from_range{};

/// The same container with exactly as much room as it needs:
/// ctc::shrunk<value>().
#if CTC_STANDARD >= 202002L
CTC_EXPORT template <auto Container>
#else
CTC_EXPORT template <const auto &Container>
#endif
constexpr auto shrunk() {
  return Container.template with_capacity<Container.size()>();
}

/// Takes away all elements for which the condition holds, and gives their
/// number.
CTC_EXPORT template <class Kind, class Self, class Condition>
constexpr size_t erase_if(detail::comparable<Kind, Self> &from,
                          Condition condition) {
  Self &self = static_cast<Self &>(from);
  const size_t before = self.size();
  self.erase_those_(condition);
  return before - self.size();
}

} // namespace ctc

#endif
