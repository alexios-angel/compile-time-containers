#ifndef CTC_MAP_HPP
#define CTC_MAP_HPP

#include "sorted.hpp"

namespace ctc {

namespace detail {
template <class Compare> struct map_kind;
template <class Compare> struct multimap_kind;
} // namespace detail

/// std::map with room for N elements inside itself. Maps with the same elements
/// are the same template argument.
CTC_EXPORT template <class Key, class Value, size_t N, class Compare = less>
struct map : detail::sorted<detail::map_kind<Compare>,
                            map<Key, Value, N, Compare>, Key, pair<Key, Value>,
                            vector<pair<Key, Value>, N>, Compare, false> {
  using base =
      detail::sorted<detail::map_kind<Compare>, map<Key, Value, N, Compare>,
                     Key, pair<Key, Value>, vector<pair<Key, Value>, N>,
                     Compare, false>;
  using base::base;
  using base::operator=;
  map() = default;
  /// Of several elements with the same key the last one stays, as if they were
  /// assigned one after the other.
  constexpr map(std::initializer_list<pair<Key, Value>> list,
                const Compare &compare = Compare())
      : base(compare) {
    this->template insert_many_<true>(list.begin(), list.end());
  }
  /// A copy with another capacity.
  template <size_t M>
  constexpr map<Key, Value, M, Compare> with_capacity() const {
    return {this->begin(), this->end(), this->get_()};
  }
};

/// std::multimap with room for N elements inside itself.
CTC_EXPORT template <class Key, class Value, size_t N, class Compare = less>
struct multimap
    : detail::sorted<detail::multimap_kind<Compare>,
                     multimap<Key, Value, N, Compare>, Key, pair<Key, Value>,
                     vector<pair<Key, Value>, N>, Compare, true> {
  using base =
      detail::sorted<detail::multimap_kind<Compare>,
                     multimap<Key, Value, N, Compare>, Key, pair<Key, Value>,
                     vector<pair<Key, Value>, N>, Compare, true>;
  using base::base;
  using base::operator=;
  using mapped_type = Value;
  multimap() = default;
  /// A copy with another capacity.
  template <size_t M>
  constexpr multimap<Key, Value, M, Compare> with_capacity() const {
    return {this->begin(), this->end(), this->get_()};
  }
};

} // namespace ctc

#endif
