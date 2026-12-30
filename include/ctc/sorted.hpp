// Elements that are always sorted by their keys: what set, map and their
// relatives are made of.
#ifndef CTC_SORTED_HPP
#define CTC_SORTED_HPP

#include "chain.hpp"
#include "keyed.hpp"

namespace ctc::detail {

template <class Kind, class Self, class Key, class T, class Row>
using sorted_base =
    reversible<Kind, Self, T,
               choose<is_same<Key, T>, typename Row::const_iterator,
                      typename Row::iterator>,
               typename Row::const_iterator>;

/// The elements lie side by side in a Row, so that a search is fast and all
/// that depends on their order is simple. What it costs is that others have to
/// move when one comes or goes.
template <class Kind, class Self, class Key, class T, class Row, class Compare,
          bool Several>
struct sorted
    : with_keys<sorted_base<Kind, Self, Key, T, Row>, Self, Key, T, Several>,
      function_of<Compare> {
  using core =
      with_keys<sorted_base<Kind, Self, Key, T, Row>, Self, Key, T, Several>;
  using key_compare = Compare;
  using typename core::const_iterator;
  using typename core::iterator;
  /// Compares elements by their keys.
  struct value_compare {
    Compare compare;
    constexpr bool operator()(const T &a, const T &b) const {
      return compare(sorted::key_of_(a), sorted::key_of_(b));
    }
  };
  /// A key as the order takes it: any type if it says so, else a key.
  template <class K>
  using asked =
      choose<is_transparent<Compare> || is_same<K, Key>, const K &, const Key>;

  Row elements_{};

  sorted() = default;
  constexpr explicit sorted(const Compare &compare)
      : function_of<Compare>(compare) {}
  template <class It, class = only_iterators<It>>
  constexpr sorted(It from, It upto, const Compare &compare = Compare())
      : function_of<Compare>(compare) {
    this->insert(from, upto);
  }
  constexpr sorted(std::initializer_list<T> list,
                   const Compare &compare = Compare())
      : function_of<Compare>(compare) {
    this->insert(list);
  }
  template <class Tag, class Range, class = when<is_range_tag<Tag>>>
  constexpr sorted(Tag /*from_range*/, Range &&range,
                   const Compare &compare = Compare())
      : function_of<Compare>(compare) {
    this->insert_range(static_cast<Range &&>(range));
  }
  using core::operator=;

  constexpr iterator begin() noexcept { return elements_.begin(); }
  constexpr const_iterator begin() const noexcept { return elements_.begin(); }
  constexpr iterator end() noexcept { return elements_.end(); }
  constexpr const_iterator end() const noexcept { return elements_.end(); }
  /// The elements lie side by side, which those of std don't.
  constexpr iterator data() noexcept { return begin(); }
  constexpr const_iterator data() const noexcept { return begin(); }
  constexpr size_t size() const noexcept { return elements_.size_; }
  /// How many elements there is room for.
  static constexpr size_t capacity() noexcept { return Row::capacity(); }
  /// Takes all elements away.
  constexpr void clear() noexcept { elements_.clear(); }
  constexpr Compare key_comp() const { return this->get_(); }
  constexpr value_compare value_comp() const { return {this->get_()}; }

  /// The first element whose key isn't less than this one.
  template <class K = Key> constexpr iterator lower_bound(const K &key) {
    return iterator_at_(bound_<false>(key));
  }
  template <class K = Key>
  constexpr const_iterator lower_bound(const K &key) const {
    return iterator_at_(bound_<false>(key));
  }
  /// The first element whose key is greater than this one.
  template <class K = Key> constexpr iterator upper_bound(const K &key) {
    return iterator_at_(bound_<true>(key));
  }
  template <class K = Key>
  constexpr const_iterator upper_bound(const K &key) const {
    return iterator_at_(bound_<true>(key));
  }
  /// Where the elements with this key begin and end.
  template <class K = Key>
  constexpr pair<iterator, iterator> equal_range(const K &key) {
    return {lower_bound(key), upper_bound(key)};
  }
  template <class K = Key>
  constexpr pair<const_iterator, const_iterator>
  equal_range(const K &key) const {
    return {lower_bound(key), upper_bound(key)};
  }
  /// The element with this key, or end(). Keys may be of any type that can be
  /// compared with them.
  template <class K = Key> constexpr iterator find(const K &key) {
    const spot found = spot_<K, false>(key);
    return iterator_at_(found.taken ? found.at : elements_.size_);
  }
  template <class K = Key> constexpr const_iterator find(const K &key) const {
    const spot found = spot_<K, false>(key);
    return iterator_at_(found.taken ? found.at : elements_.size_);
  }

  using core::erase;
  constexpr iterator erase(const_iterator from, const_iterator upto) {
    return elements_.erase(from, upto);
  }
  template <class Condition> constexpr void erase_those_(Condition &condition) {
    elements_.erase_those_(condition);
  }

  constexpr iterator iterator_at_(size_t at) {
    return begin() + static_cast<ptrdiff_t>(at);
  }
  constexpr const_iterator iterator_at_(size_t at) const {
    return begin() + static_cast<ptrdiff_t>(at);
  }
  constexpr T &changeable_(const_iterator where) {
    return elements_.element_(elements_.number_of_(where));
  }
  constexpr const Key &key_(size_t at) const {
    return this->key_of_(elements_.element_(at));
  }

  /// The number of elements in front of a key. Behind says whether those with
  /// the same key belong to them.
  template <bool Behind, class K> constexpr size_t bound_(const K &key) const {
    asked<K> wanted(key);
    const auto &compare = this->get_();
    const auto &all = elements_.places_.items;
    size_t at = 0;
    for (size_t rest = elements_.size_; rest > 0;) {
      const size_t half = rest / 2;
      if (CTC_GUESSED(Behind
                          ? !compare(wanted, this->key_of_(all[at + half]))
                          : compare(this->key_of_(all[at + half]), wanted))) {
        at += half + 1;
        rest -= half + 1;
      } else {
        rest = half;
      }
    }
    return at;
  }
  template <class K, bool Behind = Several>
  constexpr spot spot_(const K &key) const {
    const size_t at = bound_<Behind>(key);
    asked<K> wanted(key);
    return {at,
            !Behind && at < elements_.size_ && !this->get_()(wanted, key_(at))};
  }
  /// The spot in front of a hint, or the nearest one that the order allows.
  constexpr spot spot_near_(const_iterator hint, const Key &key) const {
    const size_t at = elements_.number_of_(hint);
    if (at < elements_.size_ && this->get_()(key_(at), key)) {
      return {bound_<false>(key), false};
    }
    if (at > 0 && this->get_()(key, key_(at - 1))) {
      return {bound_<true>(key), false};
    }
    return {at, false};
  }
  template <class... Arguments>
  constexpr iterator make_at_(const spot &where, Arguments &&...arguments) {
    elements_.emplace_at_(where.at, static_cast<Arguments &&>(arguments)...);
    return iterator_at_(where.at);
  }

  /// Puts elements behind the others and sorts them all at once. Where only one
  /// of each key is allowed, the first one stays, or takes the value of the
  /// later ones.
  template <bool Overwrite, class It>
  constexpr void insert_many_(It from, It upto) {
    size_t before = elements_.size_;
    for (; from != upto; ++from) {
      if (!elements_.full()) {
        elements_.emplace_back(*from);
        continue;
      }
      settle_<Overwrite>(
          before); // there may be room again, or the next one isn't new
      const T &next = *from;
      [[maybe_unused]] const auto made = this->insert(next);
      if constexpr (Overwrite) {
        made.first->second = next.second;
      }
      before = elements_.size_;
    }
    settle_<Overwrite>(before);
  }
  /// Sorts elements at the end into the others in front of them.
  template <bool Overwrite> constexpr void settle_(size_t before) {
    const size_t count = elements_.size_;
    while (before < count && (before == 0 || in_order_(before - 1, before))) {
      ++before;
    }
    if (before == count) {
      return;
    }
    const auto less = [this](size_t a, size_t b) {
      return this->get_()(key_(a - 1), key_(b - 1));
    };
    using number = number_upto<Row::capacity()>;
    number next[Row::capacity() + 1]{};
    for (size_t i = 1; i < count; ++i) {
      next[i] = static_cast<number>(i == before ? 0 : i + 1);
    }
    size_t rest = before + 1;
    const size_t others = sort_chain(next, rest, count - before, less);
    arrange(elements_, next, merge_chains(next, 1, others, less));
    if constexpr (!Several) {
      drop_repeated_<Overwrite>();
    }
  }
  constexpr bool in_order_(size_t first, size_t second) const {
    return Several ? !this->get_()(key_(second), key_(first))
                   : this->get_()(key_(first), key_(second));
  }
  template <bool Overwrite> constexpr void drop_repeated_() {
    size_t last = 0;
    for (size_t i = 1; i < elements_.size_; ++i) {
      const bool is_new = in_order_(last, i);
      last += is_new ? 1 : 0;
      if ((is_new || Overwrite) && last != i) {
        move_element(elements_, last, i);
      }
    }
    elements_.cut_(last + 1);
  }
};

} // namespace ctc::detail

#endif
