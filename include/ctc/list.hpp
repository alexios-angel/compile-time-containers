#ifndef CTC_LIST_HPP
#define CTC_LIST_HPP

#include "linked.hpp"

namespace ctc {

namespace detail {
struct list_kind;
template <class Self, class T, size_t N>
using list_with_ends =
    constructors<owned<linked<list_kind, Self, T, N, two_ways>, T>>;
} // namespace detail

/// std::list with room for N elements inside itself.
///
/// Two lists with the same elements are the same template argument if the same
/// operations made them. ctc::shrunk() makes one that only depends on the
/// elements.
CTC_EXPORT template <class T, size_t N>
struct list : detail::list_with_ends<list<T, N>, T, N> {
  using base = detail::list_with_ends<list<T, N>, T, N>;
  using base::base;
  using typename base::const_iterator;
  using typename base::iterator;
  using base::operator=;

  list() = default;
  /// From a list with another capacity.
  template <size_t M, class = detail::when<(M != N)>>
  constexpr explicit list(const list<T, M> &other)
      : list(other.begin(), other.end()) {}
  /// A copy with another capacity.
  template <size_t M> constexpr list<T, M> with_capacity() const {
    return {this->begin(), this->end()};
  }

  constexpr T &back() { return this->item_(this->prev_[0]); }
  constexpr const T &back() const { return this->item_(this->prev_[0]); }
  /// Makes the new last element from arguments.
  template <class... Arguments>
  constexpr T &emplace_back(Arguments &&...arguments) {
    return this->item_(this->link_(this->prev_[0], 0,
                                   static_cast<Arguments &&>(arguments)...));
  }
  /// Takes the last element away. There has to be one.
  constexpr void pop_back() {
    const size_t last = this->prev_[0];
    this->unlink_(this->prev_[last], last);
  }

  template <class... Arguments>
  constexpr iterator emplace(const_iterator where, Arguments &&...arguments) {
    return {
        this,
        this->link_(this->prev_[where.place], where.place,
                    static_cast<Arguments &&>(arguments)...),
    };
  }
  using base::insert;
  /// Puts elements in front of another one, and gives the first new one.
  constexpr iterator insert(const_iterator where, size_t count,
                            const T &value) {
    return insert_in_front_of(where, count, value);
  }
  template <class It, class = detail::only_iterators<It>>
  constexpr iterator insert(const_iterator where, It from, It upto) {
    return insert_in_front_of(where, from, upto);
  }
  template <class Range>
  constexpr iterator insert_range(const_iterator where, Range &&range) {
    return insert_in_front_of(where, static_cast<Range &&>(range));
  }
  using base::erase;
  constexpr iterator erase(const_iterator from, const_iterator upto) {
    const size_t before = this->prev_[from.place];
    while (this->next_[before] != upto.place) {
      this->unlink_(before, this->next_[before]);
    }
    return {this, upto.place};
  }

  /// Moves elements from another list to a place in this one. Elements live
  /// inside their list, so iterators only follow them when both lists are the
  /// same one.
  constexpr void splice(const_iterator where, list &other) {
    splice(where, other, other.begin(), other.end());
  }
  constexpr void splice(const_iterator where, list &&other) {
    splice(where, other);
  }
  constexpr void splice(const_iterator where, list &other, const_iterator one) {
    const_iterator next = one;
    splice(where, other, one, ++next);
  }
  constexpr void splice(const_iterator where, list &&other,
                        const_iterator one) {
    splice(where, other, one);
  }
  constexpr void splice(const_iterator where, list &other, const_iterator from,
                        const_iterator upto) {
    this->splice_(this->prev_[where.place], where.place, other,
                  other.prev_[from.place], from.place, upto.place);
  }
  constexpr void splice(const_iterator where, list &&other, const_iterator from,
                        const_iterator upto) {
    splice(where, other, from, upto);
  }

private:
  /// Gives the first one of the new elements.
  template <class... What>
  constexpr iterator insert_in_front_of(const_iterator where, What &&...what) {
    const size_t before = this->prev_[where.place];
    this->insert_(before, static_cast<What &&>(what)...);
    return {this, this->next_[before]};
  }
};

template <class T, class... More>
list(T, More...) -> list<T, 1 + sizeof...(More)>;

} // namespace ctc

#endif
