#ifndef CTC_UNORDERED_SET_HPP
#define CTC_UNORDERED_SET_HPP

#include "hashed.hpp"

namespace ctc {

namespace detail {
template <class Hash, class KeyEqual> struct unordered_set_kind;
template <class Hash, class KeyEqual> struct unordered_multiset_kind;
} // namespace detail

/// std::unordered_set with room for N elements inside itself. They stay in the
/// order in which they came.
CTC_EXPORT template <class Key, size_t N, class Hash = void,
                     class KeyEqual = equal_to>
struct unordered_set
    : detail::hashed<detail::unordered_set_kind<Hash, KeyEqual>,
                     unordered_set<Key, N, Hash, KeyEqual>, Key, Key, N, Hash,
                     KeyEqual, false> {
  using base = detail::hashed<detail::unordered_set_kind<Hash, KeyEqual>,
                              unordered_set<Key, N, Hash, KeyEqual>, Key, Key,
                              N, Hash, KeyEqual, false>;
  using base::base;
  using base::operator=;
  unordered_set() = default;
  /// A copy with another capacity.
  template <size_t M>
  constexpr unordered_set<Key, M, Hash, KeyEqual> with_capacity() const {
    return {
        this->begin(), this->end(), 0, this->hash_function(), this->key_eq(),
    };
  }
};

/// std::unordered_multiset with room for N elements inside itself. They stay in
/// the order in which they came, those with the same key side by side.
CTC_EXPORT template <class Key, size_t N, class Hash = void,
                     class KeyEqual = equal_to>
struct unordered_multiset
    : detail::hashed<detail::unordered_multiset_kind<Hash, KeyEqual>,
                     unordered_multiset<Key, N, Hash, KeyEqual>, Key, Key, N,
                     Hash, KeyEqual, true> {
  using base = detail::hashed<detail::unordered_multiset_kind<Hash, KeyEqual>,
                              unordered_multiset<Key, N, Hash, KeyEqual>, Key,
                              Key, N, Hash, KeyEqual, true>;
  using base::base;
  using base::operator=;
  unordered_multiset() = default;
  /// A copy with another capacity.
  template <size_t M>
  constexpr unordered_multiset<Key, M, Hash, KeyEqual> with_capacity() const {
    return {
        this->begin(), this->end(), 0, this->hash_function(), this->key_eq(),
    };
  }
};

template <class T, class... More>
unordered_set(T, More...) -> unordered_set<T, 1 + sizeof...(More)>;
template <class T, class... More>
unordered_multiset(T, More...) -> unordered_multiset<T, 1 + sizeof...(More)>;

} // namespace ctc

#endif
