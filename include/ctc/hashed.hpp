// Elements that are found by the hash of their keys: what the unordered
// containers are made of.
#ifndef CTC_HASHED_HPP
#define CTC_HASHED_HPP

#include "hash.hpp"
#include "keyed.hpp"
#include "linked.hpp"

namespace ctc::detail {

constexpr unsigned digits_of(size_t number) noexcept {
  unsigned digits = 0;
  for (; number != 0; number /= 2) {
    ++digits;
  }
  return digits;
}

/// Which elements have a hash: head_ is the last one that came, and behind_ is
/// the one before it.
template <size_t N, bool Hashes> struct buckets {
  static constexpr unsigned digits = digits_of(N - 1);
  static constexpr size_t count = static_cast<size_t>(1) << digits;
  number_upto<N> head_[count]{};
  number_upto<N> behind_[N + 1]{};
  static constexpr size_t of_(size_t hash) noexcept {
    return static_cast<size_t>(hash * 0x9E3779B97F4A7C15ULL >> (64U - digits));
  }
  /// The elements behind one that is gone have moved. Buckets that are empty
  /// now are left out, because GCC up to 14 tells a number that became 0 from
  /// one that always was, and then equal containers would be different template
  /// arguments.
  constexpr void take_out_(size_t gone) {
    buckets made;
    for (size_t i = 0; i < count; ++i) {
      if (head_[i] != 0) {
        made.head_[i] = moved_up_(head_[i], gone);
      }
    }
    for (size_t i = 1; i <= N; ++i) {
      made.behind_[i > gone ? i - 1 : i] = moved_up_(behind_[i], gone);
    }
    *this = made;
  }
  static constexpr number_upto<N> moved_up_(number_upto<N> place, size_t gone) {
    return place > gone ? place - 1 : place;
  }
};
template <size_t N> struct buckets<N, false> {
  static constexpr size_t count = 1;
};

/// Elements in the order in which they came, and the buckets that know their
/// places.
template <class T, size_t N, bool Hashes>
struct CTC_EMPTY_BASES table
    : linked<void, table<T, N, Hashes>, T, N, counted_way>,
      buckets<N, Hashes> {
  using list = linked<void, table<T, N, Hashes>, T, N, counted_way>;
  constexpr buckets<N, Hashes> &buckets_() noexcept { return *this; }
  constexpr const buckets<N, Hashes> &buckets_() const noexcept {
    return *this;
  }
  constexpr void clear() noexcept {
    list::clear();
    buckets_() = buckets<N, Hashes>();
  }
  constexpr void take_(const table &other) {
    list::take_(other);
    buckets_() = other.buckets_();
  }
  constexpr void take_(table &&other) {
    buckets_() = other.buckets_();
    list::take_(static_cast<list &&>(other));
    other.clear();
  }
};
template <class T, size_t N, bool Hashes>
struct elements : owned<table<T, N, Hashes>, T> {};

/// An iterator over the elements of one bucket.
template <class Table, class T>
struct bucket_iterator : steps<bucket_iterator<Table, T>, one_way> {
  using value_type = typename without_const<T>::type;
  using difference_type = ptrdiff_t;
  using reference = T &;
  using pointer = T *;

  const Table *table = nullptr;
  size_t place = 0;

  constexpr bucket_iterator() = default;
  constexpr bucket_iterator(const Table *of, size_t at)
      : table(of), place(at) {}
  constexpr T &operator*() const { return table->elements_.item_(place); }
  constexpr T *operator->() const { return &table->elements_.item_(place); }
  constexpr bucket_iterator &operator++() {
    place = table->next_in_bucket_(place);
    return *this;
  }
  friend constexpr bool operator==(const bucket_iterator &a,
                                   const bucket_iterator &b) {
    return a.place == b.place;
  }
};

template <class Kind, class Self, class Key, class T, class Elements>
using hashed_base =
    container<Kind, Self, T,
              choose<is_same<Key, T>, typename Elements::const_iterator,
                     typename Elements::iterator>,
              typename Elements::const_iterator>;

/// Few elements are looked at one after the other, and so are those whose keys
/// have no hash.
template <class Key, size_t N, class Hash>
inline constexpr bool uses_hashes =
    N > 8 && (!is_same<Hash, void> || is_hashable<Key>);

template <class Kind, class Self, class Key, class T, size_t N, class Hash,
          class KeyEqual, bool Several,
          class Elements = elements<T, N, uses_hashes<Key, N, Hash>>>
struct CTC_EMPTY_BASES hashed
    : with_keys<hashed_base<Kind, Self, Key, T, Elements>, Self, Key, T,
                Several>,
      function_of<choose<is_same<Hash, void>, hash, Hash>, 0>,
      function_of<KeyEqual, 1> {
  using iterator = typename hashed_base<Kind, Self, Key, T, Elements>::iterator;
  using const_iterator =
      typename hashed_base<Kind, Self, Key, T, Elements>::const_iterator;
  using core = with_keys<hashed_base<Kind, Self, Key, T, Elements>, Self, Key,
                         T, Several>;
  using hasher = choose<is_same<Hash, void>, hash, Hash>;
  using key_equal = KeyEqual;
  using local_iterator = bucket_iterator<hashed, const T>;
  using const_local_iterator = bucket_iterator<hashed, const T>;
  static constexpr bool hashes = uses_hashes<Key, N, Hash>;
  /// A key as the functions take it. The hash of ctc only is the same for
  /// different types if both are texts.
  template <class K>
  static constexpr bool any_type =
      is_transparent<KeyEqual> && is_transparent<hasher> &&
      (!is_same<Hash, void> || !is_hashable<Key> ||
       (is_text_key<Key> &&
        is_same<texts::letter_of<K>, texts::letter_of<Key>>));
  template <class K>
  using asked = choose<any_type<K> || is_same<K, Key>, const K &, const Key>;

  Elements elements_{};

  hashed() = default;
  constexpr explicit hashed(size_t /*buckets*/, const hasher &hash = hasher(),
                            const KeyEqual &equal = KeyEqual())
      : function_of<hasher, 0>(hash), function_of<KeyEqual, 1>(equal) {}
  template <class It, class = only_iterators<It>>
  constexpr hashed(It from, It upto, size_t buckets = 0,
                   const hasher &hash = hasher(),
                   const KeyEqual &equal = KeyEqual())
      : hashed(buckets, hash, equal) {
    this->insert(from, upto);
  }
  constexpr hashed(std::initializer_list<T> list, size_t buckets = 0,
                   const hasher &hash = hasher(),
                   const KeyEqual &equal = KeyEqual())
      : hashed(buckets, hash, equal) {
    this->insert(list);
  }
  template <class Tag, class Range, class = when<is_range_tag<Tag>>>
  constexpr hashed(Tag /*from_range*/, Range &&range, size_t buckets = 0,
                   const hasher &hash = hasher(),
                   const KeyEqual &equal = KeyEqual())
      : hashed(buckets, hash, equal) {
    this->insert_range(static_cast<Range &&>(range));
  }
  using core::operator=;

  constexpr iterator begin() noexcept { return elements_.begin(); }
  constexpr const_iterator begin() const noexcept { return elements_.begin(); }
  constexpr iterator end() noexcept { return elements_.end(); }
  constexpr const_iterator end() const noexcept { return elements_.end(); }
  constexpr size_t size() const noexcept { return elements_.size_; }
  /// How many elements there is room for.
  static constexpr size_t capacity() noexcept { return N; }
  /// Takes all elements away.
  constexpr void clear() noexcept { elements_.clear(); }
  constexpr hasher hash_function() const {
    return function_of<hasher, 0>::get_();
  }
  constexpr KeyEqual key_eq() const { return function_of<KeyEqual, 1>::get_(); }

  /// The element with this key, or end().
  template <class K = Key> constexpr iterator find(const K &key) {
    return iterator_at_(spot_(key).at);
  }
  template <class K = Key> constexpr const_iterator find(const K &key) const {
    return {&elements_, spot_(key).at};
  }
  /// Where the elements with this key begin and end.
  template <class K = Key>
  constexpr pair<iterator, iterator> equal_range(const K &key) {
    const size_t last = spot_(key).at;
    return {
        iterator_at_(first_like_(last)),
        iterator_at_(last == 0 ? 0 : elements_.next_[last]),
    };
  }
  template <class K = Key>
  constexpr pair<const_iterator, const_iterator>
  equal_range(const K &key) const {
    const size_t last = spot_(key).at;
    return {
        const_iterator(&elements_, first_like_(last)),
        const_iterator(&elements_, last == 0 ? 0 : elements_.next_[last]),
    };
  }

  using core::erase;
  /// While compiling, the elements behind it move, so that a container without
  /// it is the same template argument as one that never had it. Iterators to
  /// them are of no use after that.
  constexpr iterator erase(const_iterator from, const_iterator upto) {
    size_t left = 0;
    for (const_iterator it = from; it != upto; ++it) {
      ++left;
    }
    size_t at = from.place;
    for (; left > 0; --left) {
      at = drop_(at);
    }
    return iterator_at_(at);
  }
  template <class Condition> constexpr void erase_those_(Condition &condition) {
    for (size_t at = elements_.next_[0]; at != 0;) {
      at = condition(static_cast<const T &>(elements_.item_(at)))
               ? drop_(at)
               : elements_.next_[at];
    }
  }

  constexpr const_iterator cbegin() const noexcept { return begin(); }
  constexpr const_iterator cend() const noexcept { return end(); }
  constexpr const_local_iterator begin(size_t bucket) const {
    if constexpr (hashes) {
      return {this, elements_.head_[bucket]};
    } else {
      return {this, elements_.next_[bucket]};
    }
  }
  constexpr const_local_iterator end(size_t /*bucket*/) const {
    return {this, 0};
  }
  constexpr const_local_iterator cbegin(size_t bucket) const {
    return begin(bucket);
  }
  constexpr const_local_iterator cend(size_t bucket) const {
    return end(bucket);
  }
  static constexpr size_t bucket_count() noexcept {
    return buckets<N, hashes>::count;
  }
  static constexpr size_t max_bucket_count() noexcept { return bucket_count(); }
  template <class K = Key> constexpr size_t bucket(const K &key) const {
    return bucket_of_(static_cast<asked<K>>(key));
  }
  constexpr size_t bucket_size(size_t bucket) const {
    size_t count = 0;
    for (auto it = begin(bucket); it != end(bucket); ++it) {
      ++count;
    }
    return count;
  }
  constexpr float load_factor() const noexcept {
    return static_cast<float>(size()) / static_cast<float>(bucket_count());
  }
  static constexpr float max_load_factor() noexcept {
    return static_cast<float>(N) / static_cast<float>(bucket_count());
  }
  static constexpr void max_load_factor(float /*what is asked for*/) noexcept {}
  static constexpr void rehash(size_t /*buckets*/) noexcept {}
  static constexpr void reserve(size_t count) {
    CTC_REQUIRE(count <= N, "ctc: more elements than the capacity");
  }

  void compared_() const = delete; // they have no order
  /// Every element has to be in the other container as often as it is in this
  /// one, wherever that is.
  template <class Other> constexpr bool same_as_(const Other &other) const {
    if (size() != other.size()) {
      return false;
    }
    for (const T &element : elements_) {
      if (!other.has_(element, *this)) {
        return false;
      }
    }
    return true;
  }
  /// Whether an element is in here as often as in the container that it is
  /// from.
  template <class From>
  constexpr bool has_(const T &element, const From &from) const {
    if constexpr (Several) {
      return count_of_(element) == from.count_of_(element);
    } else {
      const size_t at = spot_(this->key_of_(element)).at;
      return at != 0 && elements_.item_(at) == element;
    }
  }
  constexpr size_t count_of_(const T &element) const {
    size_t count = 0;
    const auto found = equal_range(this->key_of_(element));
    for (auto it = found.first; it != found.second; ++it) {
      count += *it == element ? 1 : 0;
    }
    return count;
  }

  constexpr iterator iterator_at_(size_t place) { return {&elements_, place}; }
  constexpr T &changeable_(const_iterator where) {
    return elements_.item_(where.place);
  }
  constexpr size_t next_in_bucket_(size_t place) const {
    if constexpr (hashes) {
      return elements_.behind_[place];
    } else {
      return elements_.next_[place];
    }
  }
  template <class K>
  constexpr bool is_key_of_(size_t place, const K &key) const {
    return function_of<KeyEqual, 1>::get_()(
        this->key_of_(elements_.item_(place)), key);
  }
  template <class K> constexpr size_t bucket_of_(const K &key) const {
    if constexpr (hashes) {
      // Without /permissive-, MSVC finds the bare name in both bases.
      return buckets<N, hashes>::of_(
          static_cast<size_t>(detail::function_of<hasher, 0>::get_()(key)));
    } else {
      return 0;
    }
  }
  /// The last one of the elements with a key.
  template <class K> constexpr spot spot_(const K &key) const {
    asked<K> wanted(key);
    const size_t bucket = bucket_of_(wanted);
    size_t at = 0;
    if constexpr (hashes) {
      at = elements_.head_[bucket];
      while (at != 0 && !is_key_of_(at, wanted)) {
        at = elements_.behind_[at];
      }
    } else {
      at = elements_.prev_[0];
      while (at != 0 && !is_key_of_(at, wanted)) {
        at = elements_.prev_[at];
      }
    }
    return {at, at != 0, bucket};
  }
  constexpr spot spot_near_(const_iterator /*hint*/, const Key &key) const {
    return spot_(key);
  }
  constexpr size_t first_like_(size_t last) const {
    if constexpr (Several) {
      while (last != 0 && elements_.prev_[last] != 0 &&
             is_key_of_(elements_.prev_[last],
                        this->key_of_(elements_.item_(last)))) {
        last = elements_.prev_[last];
      }
    }
    return last;
  }
  template <class... Arguments>
  constexpr iterator make_at_(const spot &where, Arguments &&...arguments) {
    size_t before = elements_.prev_[0];
    size_t next = 0;
    if constexpr (Several) {
      if (where.taken) {
        before = where.at;
        next = elements_.next_[before];
      }
    }
    const size_t place =
        elements_.link_(before, next, static_cast<Arguments &&>(arguments)...);
    if constexpr (hashes) {
      elements_.behind_[place] = elements_.head_[where.hash];
      elements_.head_[where.hash] = static_cast<number_upto<N>>(place);
    }
    return iterator_at_(place);
  }
  /// Takes an element away, and gives the place of the next one.
  constexpr size_t drop_(size_t place) {
    if constexpr (hashes) {
      const size_t bucket = bucket_of_(this->key_of_(elements_.item_(place)));
      size_t before = 0;
      for (size_t at = elements_.head_[bucket]; at != place;
           at = elements_.behind_[at]) {
        before = at;
      }
      (before == 0 ? elements_.head_[bucket] : elements_.behind_[before]) =
          elements_.behind_[place];
      elements_.behind_[place] = 0;
    }
    const size_t next = elements_.next_[place];
    if (__builtin_is_constant_evaluated()) {
      elements_.close_(place);
      if constexpr (hashes) {
        elements_.take_out_(place);
      }
      return next > place ? next - 1 : next;
    }
    elements_.unlink_(elements_.prev_[place], place);
    return next;
  }
  template <bool Overwrite, class It>
  constexpr void insert_many_(It from, It upto) {
    for (; from != upto; ++from) {
      const T &element = *from;
      [[maybe_unused]] const auto made = this->insert(element);
      if constexpr (Overwrite) {
        made.first->second = element.second;
      }
    }
  }
};

} // namespace ctc::detail

#endif
