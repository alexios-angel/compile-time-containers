#ifndef CTC_FORWARD_LIST_HPP
#define CTC_FORWARD_LIST_HPP

#include "linked.hpp"

namespace ctc {

namespace detail {
struct forward_list_kind;
template <class Self, class T, size_t N>
using forward_list_with_front =
    constructors<owned<linked<forward_list_kind, Self, T, N, one_way>, T>>;
} // namespace detail

/// std::forward_list with room for N elements inside itself. It knows its size.
///
/// Two lists with the same elements are the same template argument if the same
/// operations made them. ctc::shrunk() makes one that only depends on the
/// elements.
CTC_EXPORT template <class T, size_t N>
struct forward_list
    : detail::forward_list_with_front<forward_list<T, N>, T, N> {
  using base = detail::forward_list_with_front<forward_list<T, N>, T, N>;
  using base::base;
  using typename base::const_iterator;
  using typename base::iterator;
  using base::operator=;

  forward_list() = default;
  /// From a list with another capacity.
  template <size_t M, class = detail::when<(M != N)>>
  constexpr explicit forward_list(const forward_list<T, M> &other)
      : forward_list(other.begin(), other.end()) {}
  /// A copy with another capacity.
  template <size_t M> constexpr forward_list<T, M> with_capacity() const {
    return {this->begin(), this->end()};
  }

  /// The place in front of the first element, behind which something can be
  /// put.
  constexpr iterator before_begin() noexcept { return {this, N + 1}; }
  constexpr const_iterator before_begin() const noexcept {
    return {this, N + 1};
  }
  constexpr const_iterator cbefore_begin() const noexcept {
    return before_begin();
  }

  template <class... Arguments>
  constexpr iterator emplace_after(const_iterator where,
                                   Arguments &&...arguments) {
    return {this, this->link_(behind(where),
                              static_cast<Arguments &&>(arguments)...)};
  }
  constexpr iterator insert_after(const_iterator where, const T &value) {
    return emplace_after(where, value);
  }
  constexpr iterator insert_after(const_iterator where, T &&value) {
    return emplace_after(where, static_cast<T &&>(value));
  }
  constexpr iterator insert_after(const_iterator where, size_t count,
                                  const T &value) {
    const size_t next = behind(where);
    this->insert_(next, count, value);
    return count == 0 ? iterator(this, where.place)
                      : iterator(this, this->prev_[next]);
  }
  template <class It, class = detail::only_iterators<It>>
  constexpr iterator insert_after(const_iterator where, It from, It upto) {
    const size_t next = behind(where), before = this->size_;
    this->insert_(next, from, upto);
    return before == this->size_ ? iterator(this, where.place)
                                 : iterator(this, this->prev_[next]);
  }
  constexpr iterator insert_after(const_iterator where,
                                  std::initializer_list<T> list) {
    return insert_after(where, list.begin(), list.end());
  }
  template <class Range>
  constexpr iterator insert_range_after(const_iterator where, Range &&range) {
    const size_t next = behind(where), before = this->size_;
    this->insert_range_(next, static_cast<Range &&>(range));
    return before == this->size_ ? iterator(this, where.place)
                                 : iterator(this, this->prev_[next]);
  }
  template <class Range> constexpr void prepend_range(Range &&range) {
    this->insert_range_(this->next_[0], static_cast<Range &&>(range));
  }
  constexpr iterator erase_after(const_iterator where) {
    this->unlink_(behind(where));
    return {this, behind(where)};
  }
  constexpr iterator erase_after(const_iterator where, const_iterator upto) {
    while (behind(where) != upto.place) {
      this->unlink_(behind(where));
    }
    return {this, upto.place};
  }

  /// Moves elements from another list behind a place in this one. Elements live
  /// inside their list, so iterators only follow them when both lists are the
  /// same one.
  constexpr void splice_after(const_iterator where, forward_list &other) {
    splice_after(where, other, other.before_begin(), other.end());
  }
  constexpr void splice_after(const_iterator where, forward_list &&other) {
    splice_after(where, other);
  }
  constexpr void splice_after(const_iterator where, forward_list &other,
                              const_iterator before) {
    const_iterator next = before;
    ++next;
    splice_after(where, other, before, ++next);
  }
  constexpr void splice_after(const_iterator where, forward_list &&other,
                              const_iterator before) {
    splice_after(where, other, before);
  }
  constexpr void splice_after(const_iterator where, forward_list &other,
                              const_iterator before, const_iterator upto) {
    this->splice_(behind(where), other, other.behind(before), upto.place);
  }
  constexpr void splice_after(const_iterator where, forward_list &&other,
                              const_iterator before, const_iterator upto) {
    splice_after(where, other, before, upto);
  }

private:
  constexpr size_t behind(const_iterator where) const {
    return this->next_[where.place > N ? 0 : where.place];
  }
};

template <class T, class... More>
forward_list(T, More...) -> forward_list<T, 1 + sizeof...(More)>;

} // namespace ctc

#endif
