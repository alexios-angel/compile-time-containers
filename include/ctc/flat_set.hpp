#ifndef CTC_FLAT_SET_HPP
#define CTC_FLAT_SET_HPP

#include "sorted.hpp"

namespace ctc {

/// As the first argument: what follows is in the right order already, and has
/// each key only once.
CTC_EXPORT struct sorted_unique_t {
  explicit sorted_unique_t() = default;
};
CTC_EXPORT inline constexpr sorted_unique_t sorted_unique{};
/// As the first argument: what follows is in the right order already.
CTC_EXPORT struct sorted_equivalent_t {
  explicit sorted_equivalent_t() = default;
};
CTC_EXPORT inline constexpr sorted_equivalent_t sorted_equivalent{};

namespace detail {

template <class Compare> struct flat_set_kind;
template <class Compare> struct flat_multiset_kind;

/// What makes a sorted container a flat one. It takes elements that are in
/// order already, and looks whether that is true, which is all that they cost.
/// It gives away all of its elements at once and never a single one.
template <class Base, class T, class Compare, bool Several> struct flat : Base {
  using in_order = choose<Several, sorted_equivalent_t, sorted_unique_t>;
  using Base::Base;
  using Base::operator=;
  flat() = default;
  template <class It, class = only_iterators<It>>
  constexpr flat(in_order /*says so*/, It from, It upto,
                 const Compare &compare = Compare())
      : Base(from, upto, compare) {}
  constexpr flat(in_order /*says so*/, std::initializer_list<T> list,
                 const Compare &compare = Compare())
      : Base(list, compare) {}

  using Base::insert;
  template <class It, class = only_iterators<It>>
  constexpr void insert(in_order /*says so*/, It from, It upto) {
    insert(from, upto);
  }
  constexpr void insert(in_order /*says so*/, std::initializer_list<T> list) {
    insert(list);
  }
  template <class Other> void merge(Other &&other) = delete;
};

/// A flat container whose elements are keys and nothing else.
template <class Base, class Row, class Compare, bool Several>
struct flat_keys : flat<Base, typename Row::value_type, Compare, Several> {
  using base = flat<Base, typename Row::value_type, Compare, Several>;
  using container_type = Row;
  using base::base;
  using base::operator=;
  using typename base::in_order;
  flat_keys() = default;
  constexpr explicit flat_keys(Row elements, const Compare &compare = Compare())
      : base(compare) {
    replace(static_cast<Row &&>(elements));
  }
  constexpr flat_keys(in_order /*says so*/, Row elements,
                      const Compare &compare = Compare())
      : flat_keys(static_cast<Row &&>(elements), compare) {}

  /// Gives away the vector with all elements.
  constexpr Row extract() && {
    Row taken = static_cast<Row &&>(this->elements_);
    this->elements_.clear();
    return taken;
  }
  /// Takes another vector instead of its own.
  constexpr void replace(Row &&elements) {
    this->elements_ = static_cast<Row &&>(elements);
    this->template settle_<false>(0);
  }
};

} // namespace detail

/// std::flat_set with room for N elements inside itself: a ctc::set that takes
/// and gives a ctc::vector.
CTC_EXPORT template <class Key, size_t N, class Compare = less>
struct flat_set
    : detail::flat_keys<detail::sorted<detail::flat_set_kind<Compare>,
                                       flat_set<Key, N, Compare>, Key, Key,
                                       vector<Key, N>, Compare, false>,
                        vector<Key, N>, Compare, false> {
  using base = detail::flat_keys<
      detail::sorted<detail::flat_set_kind<Compare>, flat_set<Key, N, Compare>,
                     Key, Key, vector<Key, N>, Compare, false>,
      vector<Key, N>, Compare, false>;
  using base::base;
  using base::operator=;
  flat_set() = default;
  /// A copy with another capacity.
  template <size_t M>
  constexpr flat_set<Key, M, Compare> with_capacity() const {
    return {this->begin(), this->end(), this->get_()};
  }
};

/// std::flat_multiset with room for N elements inside itself.
CTC_EXPORT template <class Key, size_t N, class Compare = less>
struct flat_multiset
    : detail::flat_keys<detail::sorted<detail::flat_multiset_kind<Compare>,
                                       flat_multiset<Key, N, Compare>, Key, Key,
                                       vector<Key, N>, Compare, true>,
                        vector<Key, N>, Compare, true> {
  using base =
      detail::flat_keys<detail::sorted<detail::flat_multiset_kind<Compare>,
                                       flat_multiset<Key, N, Compare>, Key, Key,
                                       vector<Key, N>, Compare, true>,
                        vector<Key, N>, Compare, true>;
  using base::base;
  using base::operator=;
  flat_multiset() = default;
  /// A copy with another capacity.
  template <size_t M>
  constexpr flat_multiset<Key, M, Compare> with_capacity() const {
    return {this->begin(), this->end(), this->get_()};
  }
};

template <class T, class... More>
flat_set(T, More...) -> flat_set<T, 1 + sizeof...(More)>;
template <class T, class... More>
flat_multiset(T, More...) -> flat_multiset<T, 1 + sizeof...(More)>;

} // namespace ctc

#endif
