// What the containers share whose elements stay in the order in which they were
// put.
#ifndef CTC_SEQUENCE_HPP
#define CTC_SEQUENCE_HPP

#include "container.hpp"

namespace ctc {

namespace detail {

/// What follows from clear(), add_(), which makes an element behind the last
/// one, and append_(), which adds several.
template <class Base, class Self, class T> struct assignable : Base {
  /// Takes these elements instead of the ones that are there.
  constexpr Self &assign(size_t count, const T &value) {
    this->me().clear();
    this->me().append_(count, value);
    return this->me();
  }
  template <class It, class = only_iterators<It>>
  constexpr Self &assign(It from, It upto) {
    this->me().clear();
    this->me().append_(from, upto);
    return this->me();
  }
  constexpr Self &assign(std::initializer_list<T> list) {
    return assign(list.begin(), list.end());
  }
  template <class Range> constexpr Self &assign_range(Range &&range) {
    this->me().clear();
    this->me().append_range_(static_cast<Range &&>(range));
    return this->me();
  }
  template <class Range> constexpr void append_range_(Range &&range) {
    for (auto &&element : range) {
      this->me().add_(static_cast<decltype(element) &&>(element));
    }
  }
};

/// What follows from emplace(), emplace_back(), and insert() and erase() with
/// two iterators.
template <class Kind, class Self, class T, class It, class ConstIt>
struct sequence : assignable<reversible<Kind, Self, T, It, ConstIt>, Self, T> {
  /// Puts an element behind the last one. There has to be room for it.
  constexpr void push_back(const T &value) {
    static_cast<Self &>(*this).add_(value);
  }
  constexpr void push_back(T &&value) {
    static_cast<Self &>(*this).add_(static_cast<T &&>(value));
  }

  constexpr It insert(ConstIt where, const T &value) {
    return this->me().emplace(where, value);
  }
  constexpr It insert(ConstIt where, T &&value) {
    return this->me().emplace(where, static_cast<T &&>(value));
  }
  constexpr It insert(ConstIt where, std::initializer_list<T> list) {
    return this->me().insert(where, list.begin(), list.end());
  }
  constexpr It erase(ConstIt where) {
    ConstIt next = where;
    return this->me().erase(where, ++next);
  }
  template <class Range> constexpr Self &append_range(Range &&range) {
    this->append_range_(static_cast<Range &&>(range));
    return this->me();
  }
};

/// The functions for the front that follow from emplace_front() and
/// insert_range().
template <class Base, class T> struct with_front : Base {
  constexpr void push_front(const T &value) { this->me().emplace_front(value); }
  constexpr void push_front(T &&value) {
    this->me().emplace_front(static_cast<T &&>(value));
  }
  template <class Range> constexpr void prepend_range(Range &&range) {
    this->me().insert_range(this->me().begin(), static_cast<Range &&>(range));
  }
};

/// For elements that lie side by side.
template <class Base, class T> struct with_data : Base {
  constexpr T *data() noexcept { return this->me().places_.items; }
  constexpr const T *data() const noexcept { return this->me().places_.items; }
};

/// The constructors of all sequences. They fill a container that is complete
/// already, so that its elements are destroyed when one of them throws.
template <class Core> struct constructors : Core {
  using value_type = typename Core::value_type;
  constructors() = default;
  constexpr explicit constructors(size_t count) { this->resize(count); }
  constexpr constructors(size_t count, const value_type &value) {
    this->append_(count, value);
  }
  template <class It, class = only_iterators<It>>
  constexpr constructors(It from, It upto) {
    this->append_(from, upto);
  }
  constexpr constructors(std::initializer_list<value_type> list) {
    this->append_(list.begin(), list.end());
  }
  template <class Tag, class Range, class = when<is_range_tag<Tag>>>
  constexpr constructors(Tag /*from_range*/, Range &&range) {
    this->append_range_(static_cast<Range &&>(range));
  }
  constexpr auto &operator=(std::initializer_list<value_type> list) {
    this->clear();
    this->append_(list.begin(), list.end());
    return this->me();
  }
};

} // namespace detail

/// Takes away all elements that are equal to a value, and gives their number.
CTC_EXPORT template <class Kind, class Self, class T, class It, class ConstIt,
                     class Value = T>
constexpr size_t erase(detail::sequence<Kind, Self, T, It, ConstIt> &from,
                       const Value &value) {
  return erase_if(from,
                  [&value](const T &element) { return element == value; });
}

} // namespace ctc

#endif
