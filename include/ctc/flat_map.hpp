#ifndef CTC_FLAT_MAP_HPP
#define CTC_FLAT_MAP_HPP

#include "flat_set.hpp"

namespace ctc {

namespace detail {

template <class Compare> struct flat_map_kind;
template <class Compare> struct flat_multimap_kind;

/// An iterator over keys and values that lie in two rows. What it gives is a
/// pair of references.
template <class Key, class Value>
struct flat_iterator : jumps<flat_iterator<Key, Value>> {
  using value_type = pair<Key, typename without_const<Value>::type>;
  using difference_type = ptrdiff_t;
  using reference = pair<const Key &, Value &>;
  /// Keeps the pair that -> looks into.
  struct pointer {
    reference kept;
    constexpr const reference *operator->() const noexcept { return &kept; }
  };
#if CTC_STANDARD <= 201703L
  using iterator_category = std::input_iterator_tag;
#endif

  const Key *key = nullptr;
  Value *value = nullptr;

  constexpr flat_iterator() = default;
  constexpr flat_iterator(const Key *at_key, Value *at_value)
      : key(at_key), value(at_value) {}
  template <class Other, class = when<is_same<const Other, Value>>>
  constexpr flat_iterator(const flat_iterator<Key, Other> &other)
      : key(other.key), value(other.value) {}

  constexpr reference operator*() const { return {*key, *value}; }
  constexpr pointer operator->() const { return {{*key, *value}}; }
  constexpr flat_iterator &operator++() { return *this += 1; }
  constexpr flat_iterator &operator--() { return *this += -1; }
  constexpr flat_iterator &operator+=(ptrdiff_t by) {
    key += by;
    value += by;
    return *this;
  }
  friend constexpr bool operator==(const flat_iterator &a,
                                   const flat_iterator &b) {
    return a.key == b.key;
  }
  friend constexpr ptrdiff_t operator-(const flat_iterator &a,
                                       const flat_iterator &b) {
    return a.key - b.key;
  }
};

/// The elements of a flat map: a row of keys, and one of values beside it.
template <class Key, class Value, size_t N> struct columns : vector<Key, N> {
  using keys = vector<Key, N>;
  using values = vector<Value, N>;
  using value_type = pair<Key, Value>;
  using iterator = flat_iterator<Key, Value>;
  using const_iterator = flat_iterator<Key, const Value>;
  static constexpr bool quiet = keys::moves_quietly && values::moves_quietly;

  values values_{};

  columns() = default;
  columns(const columns &) = default;
  constexpr columns(columns &&other) noexcept(quiet)
      : keys(static_cast<keys &&>(other)),
        values_(static_cast<values &&>(other.values_)) {
    other.clear();
  }
  columns &operator=(const columns &) = default;
  constexpr columns &operator=(columns &&other) noexcept(quiet) {
    if (this != &other) {
      keys::operator=(static_cast<keys &&>(other));
      values_ = static_cast<values &&>(other.values_);
      other.clear();
    }
    return *this;
  }
  ~columns() = default;

  constexpr iterator begin() noexcept {
    return {this->places_.items, values_.places_.items};
  }
  constexpr const_iterator begin() const noexcept {
    return {this->places_.items, values_.places_.items};
  }
  constexpr iterator end() noexcept {
    return begin() + static_cast<ptrdiff_t>(this->size_);
  }
  constexpr const_iterator end() const noexcept {
    return begin() + static_cast<ptrdiff_t>(this->size_);
  }
  constexpr size_t number_of_(const_iterator where) const {
    return static_cast<size_t>(where.key - this->places_.items);
  }

  template <class Element> constexpr void emplace_back(Element &&element) {
    emplace_at_(this->size_,
                make<value_type>(static_cast<Element &&>(element)));
  }
  constexpr void emplace_at_(size_t at, value_type &&element) {
    keys::emplace_at_(at, static_cast<Key &&>(element.first));
    values_.emplace_at_(at, static_cast<Value &&>(element.second));
  }
  constexpr void emplace_at_(size_t at, const value_type &element) {
    emplace_at_(at, value_type(element));
  }
  /// From a key, and from what its value is made of.
  template <class K, class... Arguments>
  constexpr void emplace_at_(size_t at, K &&key, Arguments &&...arguments) {
    emplace_at_(at, value_type{
                        make<Key>(static_cast<K &&>(key)),
                        make<Value>(static_cast<Arguments &&>(arguments)...),
                    });
  }
  constexpr iterator erase(const_iterator from, const_iterator upto) {
    const size_t at = number_of_(from);
    const size_t end = number_of_(upto);
    const Key *const first = this->places_.items;
    keys::erase(first + at, first + end);
    const Value *const value = values_.places_.items;
    values_.erase(value + at, value + end);
    return begin() + static_cast<ptrdiff_t>(at);
  }
  template <class Condition> constexpr void erase_those_(Condition &condition) {
    size_t kept = 0;
    for (size_t i = 0; i < this->size_; ++i) {
      const bool stays = !condition(*(cbegin_() + static_cast<ptrdiff_t>(i)));
      if (stays && kept != i) {
        move_element(*this, kept, i);
      }
      kept += stays ? 1 : 0;
    }
    cut_(kept);
  }
  constexpr void cut_(size_t size) noexcept {
    keys::cut_(size);
    values_.cut_(size);
  }
  constexpr void clear() noexcept { cut_(0); }
  constexpr const_iterator cbegin_() const noexcept { return begin(); }
};

/// The same as for a single row, but for keys and values at once.
template <class Key, class Value, size_t N>
constexpr void move_element(columns<Key, Value, N> &row, size_t to,
                            size_t from) {
  move_element(static_cast<vector<Key, N> &>(row), to, from);
  move_element(row.values_, to, from);
}
template <class Key, class Value, size_t N, class Number, size_t M>
constexpr void arrange(columns<Key, Value, N> &row, Number (&next)[M],
                       size_t first) {
  Number again[M]{};
  for (size_t i = 0; i < M; ++i) {
    again[i] = next[i];
  }
  arrange(static_cast<vector<Key, N> &>(row), again, first);
  arrange(row.values_, next, first);
}

/// A flat container whose elements are pairs of a key and a value.
template <class Kind, class Self, class Key, class Value, size_t N,
          class Compare, bool Several>
struct flat_pairs : flat<sorted<Kind, Self, Key, pair<Key, Value>,
                                columns<Key, Value, N>, Compare, Several>,
                         pair<Key, Value>, Compare, Several> {
  using base = flat<sorted<Kind, Self, Key, pair<Key, Value>,
                           columns<Key, Value, N>, Compare, Several>,
                    pair<Key, Value>, Compare, Several>;
  using mapped_type = Value;
  using key_container_type = vector<Key, N>;
  using mapped_container_type = vector<Value, N>;
  using reference = pair<const Key &, Value &>;
  using const_reference = pair<const Key &, const Value &>;
  using base::base;
  using base::operator=;
  using typename base::in_order;
  /// What extract() gives.
  struct containers {
    key_container_type keys;
    mapped_container_type values;
  };

  flat_pairs() = default;
  constexpr flat_pairs(key_container_type keys, mapped_container_type values,
                       const Compare &compare = Compare())
      : base(compare) {
    replace(static_cast<key_container_type &&>(keys),
            static_cast<mapped_container_type &&>(values));
  }
  constexpr flat_pairs(in_order /*says so*/, key_container_type keys,
                       mapped_container_type values,
                       const Compare &compare = Compare())
      : flat_pairs(static_cast<key_container_type &&>(keys),
                   static_cast<mapped_container_type &&>(values), compare) {}

  constexpr const key_container_type &keys() const noexcept {
    return this->elements_;
  }
  constexpr const mapped_container_type &values() const noexcept {
    return this->elements_.values_;
  }
  /// Keys are compared with keys, and values with values.
  template <class Other> constexpr bool same_as_(const Other &other) const {
    return keys() == other.keys() && values() == other.values();
  }
  /// Gives away the vectors with all keys and all values.
  constexpr containers extract() && {
    containers taken{
        static_cast<key_container_type &&>(this->elements_),
        static_cast<mapped_container_type &&>(this->elements_.values_),
    };
    this->elements_.clear();
    return taken;
  }
  /// Takes other vectors instead of its own.
  constexpr void replace(key_container_type &&keys,
                         mapped_container_type &&values) {
    CTC_REQUIRE(keys.size() == values.size(), "ctc: each key needs a value");
    static_cast<key_container_type &>(this->elements_) =
        static_cast<key_container_type &&>(keys);
    this->elements_.values_ = static_cast<mapped_container_type &&>(values);
    this->template settle_<false>(0);
  }
  void data() const = delete; // there is no row of pairs
};

} // namespace detail

/// std::flat_map with room for N elements inside itself. The keys lie side by
/// side and the values in a row of their own, so that a search only touches
/// keys.
CTC_EXPORT template <class Key, class Value, size_t N, class Compare = less>
struct flat_map : detail::flat_pairs<detail::flat_map_kind<Compare>,
                                     flat_map<Key, Value, N, Compare>, Key,
                                     Value, N, Compare, false> {
  using base = detail::flat_pairs<detail::flat_map_kind<Compare>,
                                  flat_map<Key, Value, N, Compare>, Key, Value,
                                  N, Compare, false>;
  using base::base;
  using base::operator=;
  flat_map() = default;
  /// A copy with another capacity.
  template <size_t M>
  constexpr flat_map<Key, Value, M, Compare> with_capacity() const {
    return {this->begin(), this->end(), this->get_()};
  }
};

/// std::flat_multimap with room for N elements inside itself.
CTC_EXPORT template <class Key, class Value, size_t N, class Compare = less>
struct flat_multimap : detail::flat_pairs<detail::flat_multimap_kind<Compare>,
                                          flat_multimap<Key, Value, N, Compare>,
                                          Key, Value, N, Compare, true> {
  using base = detail::flat_pairs<detail::flat_multimap_kind<Compare>,
                                  flat_multimap<Key, Value, N, Compare>, Key,
                                  Value, N, Compare, true>;
  using base::base;
  using base::operator=;
  flat_multimap() = default;
  /// A copy with another capacity.
  template <size_t M>
  constexpr flat_multimap<Key, Value, M, Compare> with_capacity() const {
    return {this->begin(), this->end(), this->get_()};
  }
};

} // namespace ctc

#endif
