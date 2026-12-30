#ifndef CTC_HASH_HPP
#define CTC_HASH_HPP

#include "text.hpp"

namespace ctc {

namespace detail {

using hash_number = unsigned long long;

/// Spreads what is different in two numbers over all of their bits.
constexpr hash_number mixed(hash_number a, hash_number b) noexcept {
  a = (a ^ b) * 0x9E3779B97F4A7C15ULL;
  return a ^ (a >> 32U);
}

template <class CharT>
constexpr hash_number letter_number(CharT unit) noexcept {
  if constexpr (sizeof(CharT) == 1) {
    return static_cast<unsigned char>(unit);
  } else {
    return static_cast<hash_number>(unit);
  }
}

/// Eight bytes at a time, in a form that compilers turn into a single load.
template <class CharT>
constexpr hash_number hash_of_letters(const CharT *text,
                                      size_t count) noexcept {
  hash_number hash = count;
  if constexpr (sizeof(CharT) == 1) {
    for (; count >= 8; count -= 8, text += 8) {
      hash = mixed(
          hash,
          letter_number(text[0]) | letter_number(text[1]) << 8 |
              letter_number(text[2]) << 16 | letter_number(text[3]) << 24 |
              letter_number(text[4]) << 32 | letter_number(text[5]) << 40 |
              letter_number(text[6]) << 48 | letter_number(text[7]) << 56);
    }
    hash_number rest = 0;
    for (; count > 0; --count) {
      rest = rest << 8U | letter_number(text[count - 1]);
    }
    return mixed(hash, rest);
  } else {
    for (; count > 0; --count) {
      hash = mixed(hash, letter_number(*text++));
    }
    return hash;
  }
}

template <class Key>
inline constexpr bool is_text_key =
    __is_class(Key) && !is_same<texts::letter_of<Key>, void>;
/// Whether ctc has a hash for a type. It has none for pointers, as the compiler
/// doesn't know where they point to.
template <class Key>
inline constexpr bool is_hashable =
    is_whole_number<Key> || __is_enum(Key) || is_text_key<Key>;
template <class A, class B>
inline constexpr bool is_hashable<pair<A, B>> =
    is_hashable<A> && is_hashable<B>;

} // namespace detail

/// Hashes numbers, enums, texts and pairs of those. A key has the same hash
/// while compiling and at run time.
CTC_EXPORT struct hash {
  using is_transparent = void;
  template <class Key>
  constexpr size_t operator()(const Key &key) const noexcept {
    constexpr bool is_number = detail::is_whole_number<Key> || __is_enum(Key);
    if constexpr (is_number && sizeof(Key) <= sizeof(size_t)) {
      // The containers spread numbers by themselves, and neighbours so well
      // that each has a bucket of its own. Mixed ones would fall like dice.
      return static_cast<size_t>(key);
    } else if constexpr (is_number) {
      return static_cast<size_t>(
          detail::mixed(static_cast<detail::hash_number>(key), 0));
    } else if constexpr (detail::is_text_key<Key>) {
      return static_cast<size_t>(
          detail::hash_of_letters(key.data(), key.size()));
    } else if constexpr (!detail::is_same<detail::texts::letter_of<Key>,
                                          void>) {
      return static_cast<size_t>(detail::hash_of_letters(
          static_cast<const detail::texts::letter_of<Key> *>(key),
          detail::texts::length_of<detail::texts::letter_of<Key>>(key)));
    } else {
      // Mixed twice, or (1, 2) and (2, 1) would be the same, and all pairs
      // of two equal parts, too.
      const auto first = detail::mixed((*this)(key.first), 1);
      return static_cast<size_t>(detail::mixed(first, (*this)(key.second)));
    }
  }
};

} // namespace ctc

#endif
