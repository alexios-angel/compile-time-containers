#ifndef CTC_UNORDERED_MAP_HPP
#define CTC_UNORDERED_MAP_HPP

#include "hashed.hpp"

namespace ctc {

namespace detail {
template <class Hash, class KeyEqual> struct unordered_map_kind;
template <class Hash, class KeyEqual> struct unordered_multimap_kind;
} // namespace detail

/// std::unordered_map with room for N elements inside itself. They stay in the
/// order in which they came.
CTC_EXPORT template <class Key, class Value, size_t N, class Hash = void,
                     class KeyEqual = equal_to>
struct unordered_map
    : detail::hashed<detail::unordered_map_kind<Hash, KeyEqual>,
                     unordered_map<Key, Value, N, Hash, KeyEqual>, Key,
                     pair<Key, Value>, N, Hash, KeyEqual, false> {
  using base = detail::hashed<detail::unordered_map_kind<Hash, KeyEqual>,
                              unordered_map<Key, Value, N, Hash, KeyEqual>, Key,
                              pair<Key, Value>, N, Hash, KeyEqual, false>;
  using base::base;
  using base::operator=;
  unordered_map() = default;
  /// Of several elements with the same key the last one stays, as if they were
  /// assigned one after the other.
  constexpr unordered_map(
      std::initializer_list<pair<Key, Value>> list, size_t buckets = 0,
      const typename base::hasher &hash = typename base::hasher(),
      const KeyEqual &equal = KeyEqual())
      : base(buckets, hash, equal) {
    this->template insert_many_<true>(list.begin(), list.end());
  }
  /// A copy with another capacity.
  template <size_t M>
  constexpr unordered_map<Key, Value, M, Hash, KeyEqual> with_capacity() const {
    return {
        this->begin(), this->end(), 0, this->hash_function(), this->key_eq(),
    };
  }
};

/// std::unordered_multimap with room for N elements inside itself. They stay in
/// the order in which they came, those with the same key side by side.
CTC_EXPORT template <class Key, class Value, size_t N, class Hash = void,
                     class KeyEqual = equal_to>
struct unordered_multimap
    : detail::hashed<detail::unordered_multimap_kind<Hash, KeyEqual>,
                     unordered_multimap<Key, Value, N, Hash, KeyEqual>, Key,
                     pair<Key, Value>, N, Hash, KeyEqual, true> {
  using base = detail::hashed<detail::unordered_multimap_kind<Hash, KeyEqual>,
                              unordered_multimap<Key, Value, N, Hash, KeyEqual>,
                              Key, pair<Key, Value>, N, Hash, KeyEqual, true>;
  using base::base;
  using base::operator=;
  using mapped_type = Value;
  unordered_multimap() = default;
  /// A copy with another capacity.
  template <size_t M>
  constexpr unordered_multimap<Key, Value, M, Hash, KeyEqual>
  with_capacity() const {
    return {
        this->begin(), this->end(), 0, this->hash_function(), this->key_eq(),
    };
  }
};

} // namespace ctc

#endif
