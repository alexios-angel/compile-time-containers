#ifndef CTC_SET_HPP
#define CTC_SET_HPP

#include "sorted.hpp"

namespace ctc {

namespace detail {
template <class Compare> struct set_kind;
template <class Compare> struct multiset_kind;
} // namespace detail

/// std::set with room for N elements inside itself. Sets with the same elements
/// are the same template argument.
CTC_EXPORT template <class Key, size_t N, class Compare = less>
struct set : detail::sorted<detail::set_kind<Compare>, set<Key, N, Compare>,
                            Key, Key, vector<Key, N>, Compare, false> {
  using base = detail::sorted<detail::set_kind<Compare>, set<Key, N, Compare>,
                              Key, Key, vector<Key, N>, Compare, false>;
  using base::base;
  using base::operator=;
  set() = default;
  /// A copy with another capacity.
  template <size_t M> constexpr set<Key, M, Compare> with_capacity() const {
    return {this->begin(), this->end(), this->get_()};
  }
};

/// std::multiset with room for N elements inside itself.
CTC_EXPORT template <class Key, size_t N, class Compare = less>
struct multiset
    : detail::sorted<detail::multiset_kind<Compare>, multiset<Key, N, Compare>,
                     Key, Key, vector<Key, N>, Compare, true> {
  using base =
      detail::sorted<detail::multiset_kind<Compare>, multiset<Key, N, Compare>,
                     Key, Key, vector<Key, N>, Compare, true>;
  using base::base;
  using base::operator=;
  multiset() = default;
  /// A copy with another capacity.
  template <size_t M>
  constexpr multiset<Key, M, Compare> with_capacity() const {
    return {this->begin(), this->end(), this->get_()};
  }
};

template <class T, class... More>
set(T, More...) -> set<T, 1 + sizeof...(More)>;
template <class T, class... More>
multiset(T, More...) -> multiset<T, 1 + sizeof...(More)>;

} // namespace ctc

#endif
