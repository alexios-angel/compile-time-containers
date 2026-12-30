// What sorted and hashed containers share: everything that follows from finding
// the place of a key.
#ifndef CTC_KEYED_HPP
#define CTC_KEYED_HPP

#include "function_of.hpp"
#include "pair.hpp"
#include "vector.hpp"

namespace ctc::detail {

/// Whether an order, a hash or an equality also takes other types than the key.
template <class Function, class = void>
inline constexpr bool is_transparent = false;
template <class Function>
inline constexpr bool is_transparent<
    Function,
    decltype(void(static_cast<typename Function::is_transparent *>(nullptr)))> =
    true;

/// The place of a key: where its element is, or where it would have to be.
struct spot {
  size_t at;
  bool taken;
  size_t hash = 0;
};

/// An element that was taken out of a container, and that another one can take.
template <class Key, class T> struct node {
  using value_type = T;
  using key_type = Key;
  vector<T, 1> element_;

  constexpr node() = default;
  constexpr explicit node(T &&element) {
    element_.push_back(static_cast<T &&>(element));
  }
  [[nodiscard]] constexpr bool empty() const noexcept {
    return element_.empty();
  }
  constexpr explicit operator bool() const noexcept {
    return !element_.empty();
  }
  constexpr T &value() { return element_.front(); }
  constexpr const T &value() const { return element_.front(); }
  template <class Element = T> constexpr auto &key() {
    return element_.front().first;
  }
  template <class Element = T> constexpr auto &mapped() {
    return element_.front().second;
  }
};

/// Several says whether elements with the same key are allowed. The elements of
/// a set are their own keys.
template <class Base, class Self, class Key, class T, bool Several>
struct keyed : Base {
  using key_type = Key;
  using iterator = typename Base::iterator;
  using const_iterator = typename Base::const_iterator;
  using node_type = node<Key, T>;
  using insertion = choose<Several, iterator, pair<iterator, bool>>;
  struct insert_return_type {
    iterator position;
    bool inserted;
    node_type node;
  };
  template <class K>
  using only_keys = when<!__is_constructible(const_iterator, const K &)>;

  static constexpr const Key &key_of_(const Key &key) noexcept { return key; }
  template <class Element, class = when<!is_same<Element, Key>>>
  static constexpr const Key &key_of_(const Element &element) noexcept {
    return element.first;
  }

  constexpr insertion insert(const T &element) {
    return put_(key_of_(element), element);
  }
  constexpr insertion insert(T &&element) {
    return put_(key_of_(element), static_cast<T &&>(element));
  }
  constexpr iterator insert(const_iterator hint, const T &element) {
    return put_near_(hint, key_of_(element), element);
  }
  constexpr iterator insert(const_iterator hint, T &&element) {
    return put_near_(hint, key_of_(element), static_cast<T &&>(element));
  }
  template <class It, class = only_iterators<It>>
  constexpr void insert(It from, It upto) {
    this->me().template insert_many_<false>(from, upto);
  }
  constexpr void insert(std::initializer_list<T> list) {
    insert(list.begin(), list.end());
  }
  template <class Range> constexpr void insert_range(Range &&range) {
    for (auto &&element : range) {
      emplace(static_cast<decltype(element) &&>(element));
    }
  }
  template <class... Arguments>
  constexpr insertion emplace(Arguments &&...arguments) {
    T made = make<T>(static_cast<Arguments &&>(arguments)...);
    return put_(key_of_(made), static_cast<T &&>(made));
  }
  template <class... Arguments>
  constexpr iterator emplace_hint(const_iterator hint,
                                  Arguments &&...arguments) {
    T made = make<T>(static_cast<Arguments &&>(arguments)...);
    return put_near_(hint, key_of_(made), static_cast<T &&>(made));
  }
  constexpr Self &operator=(std::initializer_list<T> list) {
    this->me().clear();
    insert(list);
    return this->me();
  }

  constexpr iterator erase(const_iterator where) {
    const_iterator next = where;
    return this->me().erase(where, ++next);
  }
  template <class K = Key, class = only_keys<K>>
  constexpr size_t erase(const K &key) {
    const size_t before = this->me().size();
    const auto found = this->me().equal_range(key);
    this->me().erase(found.first, found.second);
    return before - this->me().size();
  }
  /// Whether there is an element with this key.
  template <class K = Key> constexpr bool contains(const K &key) const {
    return this->me().find(key) != this->me().end();
  }
  template <class K = Key> constexpr size_t count(const K &key) const {
    if constexpr (Several) {
      const auto found = this->me().equal_range(key);
      size_t number = 0;
      for (auto it = found.first; it != found.second; ++it) {
        ++number;
      }
      return number;
    } else {
      return contains(key);
    }
  }

  constexpr node_type extract(const_iterator where) {
    node_type taken(static_cast<T &&>(this->me().changeable_(where)));
    erase(where);
    return taken;
  }
  template <class K = Key, class = only_keys<K>>
  constexpr node_type extract(const K &key) {
    const const_iterator found = this->me().find(key);
    return found == this->me().cend() ? node_type() : extract(found);
  }
  constexpr choose<Several, iterator, insert_return_type>
  insert(node_type &&from) {
    if constexpr (Several) {
      return from.empty() ? this->me().end()
                          : insert(static_cast<T &&>(from.value()));
    } else {
      if (from.empty()) {
        return {this->me().end(), false, node_type()};
      }
      const insertion made = insert(static_cast<T &&>(from.value()));
      if (made.second) {
        return {made.first, true, node_type()};
      }
      return {made.first, false, static_cast<node_type &&>(from)};
    }
  }
  constexpr iterator insert(const_iterator hint, node_type &&from) {
    return from.empty() ? this->me().end()
                        : insert(hint, static_cast<T &&>(from.value()));
  }
  /// Takes all elements of another container that this one doesn't have
  /// already.
  template <class Other> constexpr void merge(Other &&other) {
    for (auto it = other.cbegin(); it != other.cend();) {
      bool stays = false;
      if constexpr (!Several) {
        stays = contains(bare<Other>::key_of_(*it));
      }
      if (stays) {
        ++it;
      } else {
        insert(static_cast<T &&>(other.changeable_(it)));
        it = other.erase(it);
      }
    }
  }

  template <class K, class... Arguments>
  constexpr insertion put_(const K &key, Arguments &&...arguments) {
    const spot found = this->me().spot_(key);
    if constexpr (Several) {
      return this->me().make_at_(found,
                                 static_cast<Arguments &&>(arguments)...);
    } else {
      if (found.taken) {
        return {this->me().iterator_at_(found.at), false};
      }
      return {
          this->me().make_at_(found, static_cast<Arguments &&>(arguments)...),
          true,
      };
    }
  }
  template <class... Arguments>
  constexpr iterator put_near_([[maybe_unused]] const_iterator hint,
                               const Key &key, Arguments &&...arguments) {
    if constexpr (Several) {
      return this->me().make_at_(this->me().spot_near_(hint, key),
                                 static_cast<Arguments &&>(arguments)...);
    } else {
      return put_(key, static_cast<Arguments &&>(arguments)...).first;
    }
  }
};

/// What a container has whose keys belong to exactly one value each.
template <class Base, class Key, class T> struct mapping : Base {
  using mapped_type = decltype(T::second);
  using Base::operator=;
  using typename Base::const_iterator;
  using typename Base::iterator;
  template <class K> using only_keys = typename Base::template only_keys<K>;

  template <class K = Key> constexpr mapped_type &at(const K &key) {
    const auto found = this->me().find(key);
    const bool is_there = found != this->me().end();
    CTC_REQUIRE(is_there, "ctc: there is no element with this key");
    return found->second;
  }
  template <class K = Key> constexpr const mapped_type &at(const K &key) const {
    const auto found = this->me().find(key);
    const bool is_there = found != this->me().end();
    CTC_REQUIRE(is_there, "ctc: there is no element with this key");
    return found->second;
  }
  template <class K = Key> constexpr mapped_type &operator[](K &&key) {
    return this->put_(key, static_cast<K &&>(key)).first->second;
  }
  /// Makes a value from arguments, but only if there is none with this key.
  template <class K = Key, class... Arguments, class = only_keys<K>>
  constexpr pair<iterator, bool> try_emplace(K &&key,
                                             Arguments &&...arguments) {
    return this->put_(key, static_cast<K &&>(key),
                      static_cast<Arguments &&>(arguments)...);
  }
  template <class K = Key, class... Arguments>
  constexpr iterator try_emplace(const_iterator /*hint*/, K &&key,
                                 Arguments &&...arguments) {
    return this
        ->put_(key, static_cast<K &&>(key),
               static_cast<Arguments &&>(arguments)...)
        .first;
  }
  /// Gives a key this value, whether it had one or not.
  template <class K = Key, class V = mapped_type, class = only_keys<K>>
  constexpr pair<iterator, bool> insert_or_assign(K &&key, V &&value) {
    const auto found = this->me().find(key);
    if (found == this->me().end()) {
      return this->put_(key, static_cast<K &&>(key), static_cast<V &&>(value));
    }
    found->second = static_cast<V &&>(value);
    return {found, false};
  }
  template <class K = Key, class V = mapped_type>
  constexpr iterator insert_or_assign(const_iterator /*hint*/, K &&key,
                                      V &&value) {
    return insert_or_assign(static_cast<K &&>(key), static_cast<V &&>(value))
        .first;
  }
};

/// The base of a container with keys: a set, a map with one value for each key,
/// or one with several.
template <class Base, class Self, class Key, class T, bool Several>
using with_keys =
    choose<Several || is_same<Key, T>, keyed<Base, Self, Key, T, Several>,
           mapping<keyed<Base, Self, Key, T, Several>, Key, T>>;

} // namespace ctc::detail

#endif
