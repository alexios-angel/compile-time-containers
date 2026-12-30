#ifndef CTC_BITSET_HPP
#define CTC_BITSET_HPP

#include "string.hpp"

namespace ctc {

namespace detail {

using bits = unsigned long long;

/// How many bits are set. Compilers know this form and make one instruction of
/// it where the processor has one.
constexpr size_t ones_in(bits word) noexcept {
  word -= word >> 1U & 0x5555555555555555ULL;
  word = (word & 0x3333333333333333ULL) + (word >> 2U & 0x3333333333333333ULL);
  word = (word + (word >> 4U)) & 0x0F0F0F0F0F0F0F0FULL;
  return static_cast<size_t>(word * 0x0101010101010101ULL >> 56U);
}

} // namespace detail

/// std::bitset. All of its functions also work while compiling, and it can be a
/// template argument.
CTC_EXPORT template <size_t N> struct bitset {
  static constexpr size_t words = (N / 64) + (N % 64 != 0 || N == 0 ? 1 : 0);
  detail::bits words_[words]{};

  /// Stands for one bit of a set that can be changed.
  struct reference {
    bitset &set;
    size_t place;
    reference(const reference &) = default;
    constexpr reference(bitset &of, size_t at) : set(of), place(at) {}
    constexpr reference &operator=(bool value) noexcept {
      set.put_(place, value);
      return *this;
    }
    constexpr reference &operator=(const reference &other) noexcept {
      return *this = static_cast<bool>(other);
    }
    ~reference() = default;
    constexpr operator bool() const noexcept { return set.get_(place); }
    constexpr bool operator~() const noexcept { return !set.get_(place); }
    constexpr reference &flip() noexcept { return *this = ~*this; }
  };

  /// All words are written while compiling, because GCC up to 14 tells one that
  /// became 0 from one that always was, and then equal sets would be different
  /// template arguments.
  constexpr bitset() noexcept {
    if (__builtin_is_constant_evaluated()) {
      for (detail::bits &word : words_) {
        word = 0;
      }
    }
  }
  constexpr bitset(unsigned long long value) noexcept : bitset() {
    words_[0] = value;
    trim_();
  }
  /// From a text of two letters, whose last one is the first bit.
  template <class Text, class CharT = detail::texts::letter_of<Text>,
            class = detail::texts::only_sized_texts<CharT, Text>>
  constexpr explicit bitset(const Text &text, size_t from = 0,
                            size_t many = static_cast<size_t>(-1),
                            CharT zero = CharT('0'), CharT one = CharT('1'))
      : bitset() {
    read_(basic_string_view<CharT>(text).substr(from, many), zero, one);
  }
  template <class CharT>
  constexpr explicit bitset(const CharT *text) : bitset() {
    read_(basic_string_view<CharT>(text), CharT('0'), CharT('1'));
  }
  template <class CharT>
  constexpr bitset(const CharT *text, size_t many, CharT zero = CharT('0'),
                   CharT one = CharT('1'))
      : bitset() {
    const bool is_whole = many == static_cast<size_t>(-1);
    read_(is_whole ? basic_string_view<CharT>(text)
                   : basic_string_view<CharT>(text, many),
          zero, one);
  }

  static constexpr size_t size() noexcept { return N; }
  constexpr size_t count() const noexcept {
    size_t sum = 0;
    for (const detail::bits word : words_) {
      sum += detail::ones_in(word);
    }
    return sum;
  }
  constexpr bool all() const noexcept { return (~*this).none(); }
  constexpr bool any() const noexcept { return !none(); }
  constexpr bool none() const noexcept {
    detail::bits any_of_them = 0;
    for (const detail::bits word : words_) {
      any_of_them |= word;
    }
    return any_of_them == 0;
  }
  /// Whether a bit is set.
  constexpr bool test(size_t place) const {
    CTC_REQUIRE(place < N, "ctc: there is no bit with this number");
    return get_(place);
  }
  constexpr bool operator[](size_t place) const { return test(place); }
  constexpr reference operator[](size_t place) {
    CTC_REQUIRE(place < N, "ctc: there is no bit with this number");
    return {*this, place};
  }

  constexpr bitset &set() noexcept { return *this = ~bitset(); }
  constexpr bitset &set(size_t place, bool value = true) {
    CTC_REQUIRE(place < N, "ctc: there is no bit with this number");
    put_(place, value);
    return *this;
  }
  constexpr bitset &reset() noexcept { return *this = bitset(); }
  constexpr bitset &reset(size_t place) { return set(place, false); }
  /// Turns all bits around.
  constexpr bitset &flip() noexcept { return *this = ~*this; }
  constexpr bitset &flip(size_t place) { return set(place, !test(place)); }

  constexpr bitset &operator&=(const bitset &other) noexcept {
    for (size_t i = 0; i < words; ++i) {
      words_[i] &= other.words_[i];
    }
    return *this;
  }
  constexpr bitset &operator|=(const bitset &other) noexcept {
    for (size_t i = 0; i < words; ++i) {
      words_[i] |= other.words_[i];
    }
    return *this;
  }
  constexpr bitset &operator^=(const bitset &other) noexcept {
    for (size_t i = 0; i < words; ++i) {
      words_[i] ^= other.words_[i];
    }
    return *this;
  }
  constexpr bitset &operator<<=(size_t by) noexcept {
    for (size_t i = words; i > 0; --i) {
      words_[i - 1] = by > i * 64 ? 0 : word_below_((i * 64) - by);
    }
    trim_();
    return *this;
  }
  constexpr bitset &operator>>=(size_t by) noexcept {
    for (size_t i = 0; i < words; ++i) {
      words_[i] = by >= N ? 0 : word_below_(((i + 1) * 64) + by);
    }
    return *this;
  }
  constexpr bitset operator~() const noexcept {
    bitset other;
    for (size_t i = 0; i < words; ++i) {
      other.words_[i] = ~words_[i];
    }
    other.trim_();
    return other;
  }
  constexpr bitset operator<<(size_t by) const noexcept {
    return bitset(*this) <<= by;
  }
  constexpr bitset operator>>(size_t by) const noexcept {
    return bitset(*this) >>= by;
  }
  friend constexpr bitset operator&(bitset a, const bitset &b) noexcept {
    return a &= b;
  }
  friend constexpr bitset operator|(bitset a, const bitset &b) noexcept {
    return a |= b;
  }
  friend constexpr bitset operator^(bitset a, const bitset &b) noexcept {
    return a ^= b;
  }
  friend constexpr bool operator==(const bitset &a, const bitset &b) noexcept {
    return detail::same_bytes(a.words_, b.words_, words);
  }
  friend constexpr bool operator!=(const bitset &a, const bitset &b) noexcept {
    return !(a == b);
  }

  constexpr unsigned long long to_ullong() const {
    CTC_REQUIRE(*this >> 64 == bitset(), "ctc: the number is too large");
    return words_[0];
  }
  constexpr unsigned long to_ulong() const {
    const unsigned long long number = to_ullong();
    CTC_REQUIRE(static_cast<unsigned long>(number) == number,
                "ctc: the number is too large");
    return static_cast<unsigned long>(number);
  }
  template <class CharT = char>
  constexpr basic_string<CharT, N> to_string(CharT zero = CharT('0'),
                                             CharT one = CharT('1')) const {
    basic_string<CharT, N> text;
    for (size_t i = N; i > 0; --i) {
      text.push_back(get_(i - 1) ? one : zero);
    }
    return text;
  }

  constexpr bool get_(size_t place) const noexcept {
    return (words_[place / 64] >> place % 64 & 1) != 0;
  }
  constexpr void put_(size_t place, bool value) noexcept {
    const detail::bits bit = 1ULL << place % 64;
    words_[place / 64] =
        value ? words_[place / 64] | bit : words_[place / 64] & ~bit;
  }
  /// The 64 bits in front of a place, which may lie in two words or behind the
  /// last one.
  constexpr detail::bits word_below_(size_t upto) const noexcept {
    const size_t high = upto / 64;
    const size_t shift = upto % 64;
    const detail::bits upper =
        high < words && shift > 0 ? words_[high] << (64 - shift) : 0;
    const detail::bits lower =
        high > 0 && high <= words ? words_[high - 1] >> shift : 0;
    return upper | lower;
  }
  /// The last word may have more bits than there are.
  constexpr void trim_() noexcept {
    if constexpr (N % 64 != 0) {
      words_[words - 1] &= ~0ULL >> (64 - (N % 64));
    } else if constexpr (N == 0) {
      words_[0] = 0;
    }
  }
  template <class CharT>
  constexpr void read_(basic_string_view<CharT> text, CharT zero, CharT one) {
    const size_t many = text.size() < N ? text.size() : N;
    for (size_t i = 0; i < text.size(); ++i) {
      CTC_REQUIRE(text[i] == zero || text[i] == one,
                  "ctc: this letter isn't a bit");
      if (i < many) {
        put_(many - 1 - i, text[i] == one);
      }
    }
  }
};

/// Writes the bits as text, the last one first.
CTC_EXPORT template <class Stream, size_t N>
auto operator<<(Stream &out, const bitset<N> &bits)
    -> decltype(out << bits.template to_string<typename Stream::char_type>()) {
  return out << bits.template to_string<typename Stream::char_type>();
}
/// Reads up to N zeros and ones.
CTC_EXPORT template <class Stream, size_t N>
auto operator>>(Stream &in, bitset<N> &bits)
    -> decltype((in.rdbuf()->snextc(), in)) {
  using letter = typename Stream::char_type;
  using traits = typename Stream::traits_type;
  const typename detail::texts::reader<Stream>::sentry ready(in);
  if (!ready) {
    return in;
  }
  basic_string<letter, N> text;
  auto next = in.rdbuf()->sgetc();
  while (!text.full() && (traits::to_char_type(next) == letter('0') ||
                          traits::to_char_type(next) == letter('1'))) {
    text.push_back(traits::to_char_type(next));
    next = in.rdbuf()->snextc();
  }
  if (traits::eq_int_type(next, traits::eof())) {
    in.setstate(Stream::eofbit);
  }
  if (text.empty() && N > 0) {
    in.setstate(Stream::failbit);
  } else {
    bits = bitset<N>(text);
  }
  return in;
}

} // namespace ctc

#endif
