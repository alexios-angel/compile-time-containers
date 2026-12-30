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
  /// The bits that the last word has.
  static constexpr detail::bits last_ =
      N == 0 ? 0 : ~0ULL >> (((words * 64) - N) % 64);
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
  constexpr bool all() const noexcept {
    for (size_t i = 0; i + 1 < words; ++i) {
      if (words_[i] != ~0ULL) {
        return false;
      }
    }
    return words_[words - 1] == last_;
  }
  constexpr bool any() const noexcept { return !none(); }
  constexpr bool none() const noexcept {
    for (const detail::bits word : words_) {
      if (word != 0) {
        return false;
      }
    }
    return true;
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
  // What comes from the next word is shifted twice, because a shift by 64 has
  // no meaning.
  constexpr bitset &operator<<=(size_t by) noexcept {
    const size_t whole = detail::smaller_of(by / 64, words);
    const size_t part = by % 64;
    for (size_t i = words; i > whole + 1; --i) {
      words_[i - 1] = (words_[i - 1 - whole] << part) |
                      (words_[i - 2 - whole] >> 1U >> (63 - part));
    }
    if (whole < words) {
      words_[whole] = words_[0] << part;
    }
    detail::fill(words_, 0, whole, 0ULL);
    trim_();
    return *this;
  }
  constexpr bitset &operator>>=(size_t by) noexcept {
    const size_t whole = detail::smaller_of(by / 64, words);
    const size_t part = by % 64;
    for (size_t i = whole; i + 1 < words; ++i) {
      words_[i - whole] =
          (words_[i] >> part) | (words_[i + 1] << 1U << (63 - part));
    }
    if (whole < words) {
      words_[words - 1 - whole] = words_[words - 1] >> part;
    }
    detail::fill(words_, words - whole, whole, 0ULL);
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
    const bool fits = static_cast<unsigned long>(number) == number;
    CTC_REQUIRE(fits, "ctc: the number is too large");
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
  /// The last word may have more bits than there are.
  constexpr void trim_() noexcept { words_[words - 1] &= last_; }
  template <class CharT>
  constexpr void read_(basic_string_view<CharT> text, CharT zero, CharT one) {
    const size_t many = text.size() < N ? text.size() : N;
    for (size_t i = 0; i < text.size(); ++i) {
      const bool is_bit = text[i] == zero || text[i] == one;
      CTC_REQUIRE(is_bit, "ctc: this letter isn't a bit");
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
/// Reads up to N zeros and ones, and doesn't look at what follows them.
CTC_EXPORT template <class Stream, size_t N>
auto operator>>(Stream &in, bitset<N> &bits)
    -> decltype((in.rdbuf()->sbumpc(), in)) {
  using letter = typename Stream::char_type;
  using traits = typename Stream::traits_type;
  const typename detail::texts::reader<Stream>::sentry ready(in);
  if (!ready) {
    return in;
  }
  basic_string<letter, N> text;
  typename Stream::iostate state = Stream::goodbit;
  while (!text.full()) {
    const auto next = in.rdbuf()->sgetc();
    const letter unit = traits::to_char_type(next);
    if (traits::eq_int_type(next, traits::eof())) {
      state = Stream::eofbit;
      break;
    }
    if (unit != letter('0') && unit != letter('1')) {
      break;
    }
    text.push_back(unit);
    in.rdbuf()->sbumpc();
  }
  if (text.empty() && N > 0) {
    state |= Stream::failbit;
  } else {
    bits = bitset<N>(text);
  }
  in.setstate(state);
  return in;
}

} // namespace ctc

#endif
