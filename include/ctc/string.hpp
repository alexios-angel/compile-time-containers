#ifndef CTC_STRING_HPP
#define CTC_STRING_HPP

#include "row.hpp"
#include "string_view.hpp"

namespace ctc {

CTC_EXPORT template <class CharT, size_t N> struct basic_string;

namespace detail {
struct string_kind;
template <class Self, class CharT, size_t N>
using string_base = texts::questions<
    Self, CharT, owned<row<string_kind, Self, CharT, N, shape::text>, CharT>>;

namespace texts {

/// How many letters another part of a sum can have. Nobody knows that of a
/// view, so that its letters have to fit.
template <class CharT, class Part> inline constexpr size_t most_letters = 0;
template <class CharT> inline constexpr size_t most_letters<CharT, CharT> = 1;
template <class CharT, size_t M>
inline constexpr size_t most_letters<CharT, CharT[M]> = M - 1;
template <class CharT, size_t N>
inline constexpr size_t most_letters<CharT, basic_string<CharT, N>> = N;

template <class CharT, class Part>
using only_parts =
    when<is_same<Part, CharT> || is_same<letter_of<Part>, CharT>>;
template <class CharT, class Place>
using only_places =
    when<is_same<Place, CharT *> || is_same<Place, const CharT *>>;

/// Letters are given as a text, a part of a text, a pointer and a number, a
/// letter, a number and a letter, or two iterators.
template <class CharT, class First>
using only_letters = when<is_same<letter_of<First>, CharT> ||
                          is_whole_number<First> || can_step<First>>;
/// Whether they lie side by side already, so that a view of them is enough.
template <class CharT, class First, class... Rest>
inline constexpr bool are_a_text =
    is_same<letter_of<First>, CharT> && (is_whole_number<Rest> && ...);

/// The value of a digit in a system with more than ten of them.
template <class CharT> constexpr int digit_of(CharT unit) {
  if (unit >= CharT('0') && unit <= CharT('9')) {
    return static_cast<int>(unit - CharT('0'));
  }
  if (unit >= CharT('a') && unit <= CharT('z')) {
    return static_cast<int>(unit - CharT('a')) + 10;
  }
  if (unit >= CharT('A') && unit <= CharT('Z')) {
    return static_cast<int>(unit - CharT('A')) + 10;
  }
  return 99;
}

/// Takes 0x from the beginning of a text if the system allows it and a digit
/// follows, and finds out which system is meant if nobody has said so.
template <class CharT>
constexpr void read_system(basic_string_view<CharT> &text, int &base) {
  const bool zero = text.starts_with(CharT('0'));
  if ((base == 0 || base == 16) && zero && text.size() > 2 &&
      digit_of(text[1]) == digit_of('x') && digit_of(text[2]) < 16) {
    text.remove_prefix(2);
    base = 16;
  }
  if (base == 0) {
    base = zero ? 8 : 10;
  }
}

/// The whole number at the beginning of a text, as std::stoi() and its
/// relatives read it.
template <class Number, class CharT>
constexpr Number read_number(basic_string_view<CharT> text, size_t *read,
                             int base) {
  constexpr bool has_sign = static_cast<Number>(-1) < static_cast<Number>(1);
  const size_t size = text.size();
  while (!text.empty() && is_blank(text.front())) {
    text.remove_prefix(1);
  }
  const bool negative = text.starts_with(CharT('-'));
  if (negative || text.starts_with(CharT('+'))) {
    text.remove_prefix(1);
  }
  read_system(text, base);
  CTC_REQUIRE(!text.empty() && digit_of(text.front()) < base,
              "ctc: there is no number at the start of this text");
  const unsigned long long most =
      (~0ULL >> (64 - (8 * sizeof(Number)) + (has_sign ? 1 : 0))) +
      (has_sign && negative ? 1 : 0);
  unsigned long long value = 0;
  for (; !text.empty() && digit_of(text.front()) < base;
       text.remove_prefix(1)) {
    const auto digit = static_cast<unsigned long long>(digit_of(text.front()));
    CTC_REQUIRE(value <= (most - digit) / static_cast<unsigned long long>(base),
                "ctc: this number is too large for its type");
    value = (value * static_cast<unsigned long long>(base)) + digit;
  }
  if (read != nullptr) {
    *read = size - text.size();
  }
  return static_cast<Number>(negative ? 0 - value : value);
}

} // namespace texts
} // namespace detail

/// std::basic_string with room for N letters inside itself, and one more for
/// the terminator.
CTC_EXPORT template <class CharT, size_t N>
struct basic_string : detail::string_base<basic_string<CharT, N>, CharT, N> {
  using base = detail::string_base<basic_string<CharT, N>, CharT, N>;
  using view_type = basic_string_view<CharT>;
  using base::npos;

  basic_string() = default;
  constexpr basic_string(size_t count, CharT unit) {
    this->append_(count, unit);
  }
  template <class It, class = detail::only_iterators<It>>
  constexpr basic_string(It from, It upto) {
    this->append_(from, upto);
  }
  /// From letters in braces. {3, 'x'} are not two letters, but 'x' three times.
  template <class Unit, class = detail::when<detail::is_same<Unit, CharT>>>
  constexpr basic_string(std::initializer_list<Unit> list) {
    append(list);
  }
  template <class Tag, class Range,
            class = detail::when<detail::is_range_tag<Tag>>>
  constexpr basic_string(Tag /*from_range*/, Range &&range) {
    this->append_range(static_cast<Range &&>(range));
  }
  /// From a text in quotes, which may have terminators inside.
  template <size_t M> constexpr basic_string(const CharT (&text)[M]) {
    this->append_some_(text, M - 1);
  }
  /// From an array or a pointer, up to the terminator.
  template <size_t M> constexpr basic_string(CharT (&text)[M]) { append(text); }
  template <class Pointer, class = detail::texts::only_places<CharT, Pointer>>
  constexpr basic_string(Pointer text) {
    append(text);
  }
  /// From everything that has data() and size(). It may be longer than this
  /// string can be, so that nothing does it by itself.
  template <class Text, class = detail::texts::only_sized_texts<CharT, Text>>
  constexpr explicit basic_string(const Text &text) {
    append(text);
  }
  /// From a part of a text, or from as many letters behind a pointer as the
  /// only number says.
  template <class Text, class... Count,
            class = detail::texts::only_texts<CharT, Text>>
  constexpr basic_string(const Text &text, size_t from, Count... count) {
    append(text, from, count...);
  }

  template <class Text, class = detail::texts::only_texts<CharT, Text>>
  constexpr basic_string &operator=(const Text &text) {
    assign(text);
    return *this;
  }
  constexpr basic_string &operator=(std::initializer_list<CharT> list) {
    assign(list);
    return *this;
  }
  constexpr basic_string &operator=(CharT unit) {
    assign(1, unit);
    return *this;
  }

  /// A string_view doesn't take the string by itself, so the string gives one.
  constexpr operator basic_string_view<CharT>() const noexcept {
    return this->view();
  }
  /// The text with a zero behind it, for functions of C.
  constexpr const CharT *c_str() const noexcept { return this->data(); }
  /// A copy with another capacity.
  template <size_t M> constexpr basic_string<CharT, M> with_capacity() const {
    return {this->begin(), this->end()};
  }
  using base::substr;
  /// A copy of a part whose place is known while compiling, with just as much
  /// room as it can need.
  template <size_t From, size_t Count = npos> constexpr auto substr() const {
    static_assert(From <= N, "ctc: the text ends in front of this position");
    return basic_string<CharT, (Count < N - From ? Count : N - From)>(
        substr(From, Count));
  }

  // What append(), assign(), insert() and replace() put into the string is a
  // text, a part of a text, a pointer and the number of letters behind it, a
  // number and a letter, or two iterators. A place is a number or an iterator.

  template <class First, class... Rest,
            class = detail::texts::only_letters<CharT, First>>
  constexpr basic_string &append(const First &first, const Rest &...rest) {
    if constexpr (detail::texts::are_a_text<CharT, First, Rest...>) {
      const view_type text = detail::texts::view_of<CharT>(first, rest...);
      this->append_some_(text.data_, text.size_);
    } else if constexpr (detail::is_whole_number<First>) {
      this->append_(static_cast<size_t>(first), static_cast<CharT>(rest)...);
    } else {
      this->append_(first, rest...);
    }
    return *this;
  }
  constexpr basic_string &append(std::initializer_list<CharT> list) {
    return append(list.begin(), list.end());
  }

  template <class First, class... Rest,
            class = detail::texts::only_letters<CharT, First>>
  constexpr basic_string &assign(const First &first, const Rest &...rest) {
    return change(0, npos, first, rest...);
  }
  constexpr basic_string &assign(std::initializer_list<CharT> list) {
    return assign(list.begin(), list.size());
  }

  template <class Place, class First, class... Rest,
            class = detail::texts::only_letters<CharT, First>>
  constexpr decltype(auto) insert(Place where, const First &first,
                                  const Rest &...rest) {
    if constexpr (detail::is_whole_number<Place>) {
      return change(static_cast<size_t>(where), 0, first, rest...);
    } else {
      const size_t at = this->number_of_(where);
      change(at, 0, first, rest...);
      return this->begin() + at;
    }
  }
  template <class Place, class = detail::texts::only_places<CharT, Place>>
  constexpr CharT *insert(Place where, CharT unit) {
    return insert(where, 1, unit);
  }
  template <class Place, class = detail::texts::only_places<CharT, Place>>
  constexpr CharT *insert(Place where, std::initializer_list<CharT> list) {
    return insert(where, list.begin(), list.size());
  }

  /// The part begins at a place, and a number of letters or another place says
  /// where it ends.
  template <class Place, class End, class First, class... Rest,
            class = detail::texts::only_letters<CharT, First>>
  constexpr basic_string &replace(Place from, End upto, const First &first,
                                  const Rest &...rest) {
    if constexpr (detail::is_whole_number<Place>) {
      return change(static_cast<size_t>(from), static_cast<size_t>(upto), first,
                    rest...);
    } else {
      return change(this->number_of_(from), static_cast<size_t>(upto - from),
                    first, rest...);
    }
  }
  template <class Place, class = detail::texts::only_places<CharT, Place>>
  constexpr basic_string &replace(Place from, Place upto,
                                  std::initializer_list<CharT> list) {
    return replace(from, upto, list.begin(), list.size());
  }
  template <class Range>
  constexpr basic_string &replace_with_range(const CharT *from,
                                             const CharT *upto, Range &&range) {
    return replace(from, upto,
                   basic_string(from_range, static_cast<Range &&>(range)));
  }

  // It is a template because otherwise the number 0 could be a place as well.
  template <class Place, class... End,
            class = detail::texts::only_places<CharT, Place>>
  constexpr CharT *erase(Place from, End... upto) {
    return base::erase(from, upto...);
  }
  constexpr basic_string &erase(size_t at = 0, size_t count = npos) {
    return change(at, count, view_type());
  }

  template <class Text, class = detail::texts::only_texts<CharT, Text>>
  constexpr basic_string &operator+=(const Text &text) {
    return append(text);
  }
  constexpr basic_string &operator+=(std::initializer_list<CharT> list) {
    return append(list);
  }
  constexpr basic_string &operator+=(CharT unit) {
    this->add_(unit);
    return *this;
  }

  /// Lets a function write into the string: it gets the place and the number of
  /// letters that there is room for, and gives the number that it has written.
  template <class Operation>
  constexpr void resize_and_overwrite(size_t count, Operation operation) {
    this->resize(count);
    this->cut_(static_cast<size_t>(
        static_cast<Operation &&>(operation)(this->data(), count)));
  }

private:
  /// Puts letters in the place of a part of this text.
  template <class First, class... Rest>
  constexpr basic_string &change(size_t at, size_t count, const First &first,
                                 const Rest &...rest) {
    count = this->substr(at, count).size();
    if constexpr (detail::texts::are_a_text<CharT, First, Rest...>) {
      const view_type by = detail::texts::view_of<CharT>(first, rest...);
      if (!moves_with(by, at, count)) {
        return change_to(at, count, by);
      }
    }
    return change_to(at, count, basic_string().append(first, rest...).view());
  }
  /// Whether letters may be a part of this text that other letters are written
  /// to before they are read. While compiling, nobody can ask where they are.
  constexpr bool moves_with(view_type by, size_t at, size_t count) const {
    if (by.empty() || at == this->size_ || (at == 0 && count == this->size_)) {
      return false;
    }
    const CharT *const here = this->data();
    return __builtin_is_constant_evaluated() ||
           (by.end() > here && by.begin() < here + this->size_);
  }
  constexpr basic_string &change_to(size_t at, size_t count, view_type by) {
    const size_t before = this->size_;
    const size_t size = before - count + by.size();
    CTC_REQUIRE(by.size() <= N - (before - count),
                "ctc: more letters than the capacity");
    if (by.size() != count) {
      detail::slide(this->places_.items, at + by.size(), at + count,
                    before - count - at);
    }
    detail::copy_to(this->places_.items, at, by.data(), by.size());
    detail::vacate(this->places_.items, size, before);
    this->end_at_(size);
    return *this;
  }
};

template <class CharT, size_t M>
basic_string(const CharT (&)[M]) -> basic_string<CharT, M - 1>;

CTC_EXPORT template <size_t N> using string = basic_string<char, N>;
CTC_EXPORT template <size_t N> using wstring = basic_string<wchar_t, N>;
CTC_EXPORT template <size_t N> using u16string = basic_string<char16_t, N>;
CTC_EXPORT template <size_t N> using u32string = basic_string<char32_t, N>;
#ifdef __cpp_char8_t
CTC_EXPORT template <size_t N> using u8string = basic_string<char8_t, N>;
#endif

/// A string with just as much room as a text in quotes needs.
CTC_EXPORT template <class CharT, size_t M>
constexpr basic_string<CharT, M - 1> make_string(const CharT (&text)[M]) {
  return text;
}

/// The sum of a string and a text or a letter has room for both.
CTC_EXPORT template <class CharT, size_t N, class Part,
                     class = detail::texts::only_parts<CharT, Part>>
constexpr auto operator+(const basic_string<CharT, N> &a, const Part &b) {
  basic_string<CharT, N + detail::texts::most_letters<CharT, Part>> sum(a);
  sum += b;
  return sum;
}
CTC_EXPORT template <
    class Part, class CharT, size_t N,
    class = detail::texts::only_parts<CharT, Part>,
    class = detail::when<(!__is_class(Part) ||
                          detail::texts::most_letters<CharT, Part> == 0)>>
constexpr auto operator+(const Part &a, const basic_string<CharT, N> &b) {
  basic_string<CharT, N + detail::texts::most_letters<CharT, Part>> sum;
  sum += a;
  sum += b;
  return sum;
}

/// A whole number as a text.
CTC_EXPORT template <class Number, size_t Digits = 20,
                     class = detail::when<detail::is_whole_number<Number>>>
constexpr string<Digits> to_string(Number value) {
  const bool negative =
      value < static_cast<Number>(1) && value != static_cast<Number>(0);
  auto rest = static_cast<unsigned long long>(value);
  if (negative) {
    rest = 0 - rest;
  }
  char digits[Digits]{};
  size_t first = Digits;
  do {
    digits[--first] = static_cast<char>('0' + (rest % 10));
    rest /= 10;
  } while (rest > 0);
  if (negative) {
    digits[--first] = '-';
  }
  return {digits + first, digits + Digits};
}

/// The whole number at the beginning of a text, as in std. A text without one,
/// or with one that is too large, breaks a promise: it is a compile error while
/// compiling, and ends the program at run time.
CTC_EXPORT template <class Text, class CharT = detail::texts::letter_of<Text>>
constexpr int stoi(const Text &text, size_t *read = nullptr, int base = 10) {
  return detail::texts::read_number<int>(detail::texts::view_of<CharT>(text),
                                         read, base);
}
CTC_EXPORT template <class Text, class CharT = detail::texts::letter_of<Text>>
constexpr long stol(const Text &text, size_t *read = nullptr, int base = 10) {
  return detail::texts::read_number<long>(detail::texts::view_of<CharT>(text),
                                          read, base);
}
CTC_EXPORT template <class Text, class CharT = detail::texts::letter_of<Text>>
constexpr unsigned long stoul(const Text &text, size_t *read = nullptr,
                              int base = 10) {
  return detail::texts::read_number<unsigned long>(
      detail::texts::view_of<CharT>(text), read, base);
}
CTC_EXPORT template <class Text, class CharT = detail::texts::letter_of<Text>>
constexpr long long stoll(const Text &text, size_t *read = nullptr,
                          int base = 10) {
  return detail::texts::read_number<long long>(
      detail::texts::view_of<CharT>(text), read, base);
}
CTC_EXPORT template <class Text, class CharT = detail::texts::letter_of<Text>>
constexpr unsigned long long stoull(const Text &text, size_t *read = nullptr,
                                    int base = 10) {
  return detail::texts::read_number<unsigned long long>(
      detail::texts::view_of<CharT>(text), read, base);
}

/// Reads a word from a stream of std. A word that is longer than the string
/// stays in the stream from there on, as it does for an array of letters.
CTC_EXPORT template <class Stream, class CharT, size_t N>
auto operator>>(Stream &in, basic_string<CharT, N> &text)
    -> decltype((in.rdbuf()->snextc(), in)) {
  using traits = typename Stream::traits_type;
  const typename detail::texts::reader<Stream>::sentry ready(in);
  if (!ready) {
    return in;
  }
  text.clear();
  const size_t most = in.width() > 0 && static_cast<size_t>(in.width()) < N
                          ? static_cast<size_t>(in.width())
                          : N;
  auto next = in.rdbuf()->sgetc();
  for (; !traits::eq_int_type(next, traits::eof()) && text.size() < most &&
         !detail::texts::is_blank(traits::to_char_type(next));
       next = in.rdbuf()->snextc()) {
    text.push_back(traits::to_char_type(next));
  }
  in.width(0);
  if (traits::eq_int_type(next, traits::eof())) {
    in.setstate(Stream::eofbit);
  }
  if (text.empty()) {
    in.setstate(Stream::failbit);
  }
  return in;
}

/// Reads up to a letter, which is taken from the stream as well. When there are
/// more in front of it than the string has room for, the stream fails behind
/// the last one that it took, as it does for an array of letters.
CTC_EXPORT template <class Stream, class CharT, size_t N>
auto getline(Stream &in, basic_string<CharT, N> &text, CharT end)
    -> decltype((in.rdbuf()->snextc(), in)) {
  using traits = typename Stream::traits_type;
  const typename detail::texts::reader<Stream>::sentry ready(in, true);
  if (!ready) {
    return in;
  }
  text.clear();
  for (auto next = in.rdbuf()->sgetc();; next = in.rdbuf()->snextc()) {
    if (traits::eq_int_type(next, traits::eof())) {
      in.setstate(text.empty() ? Stream::eofbit | Stream::failbit
                               : Stream::eofbit);
      return in;
    }
    if (traits::to_char_type(next) == end) {
      in.rdbuf()->sbumpc();
      return in;
    }
    if (text.full()) {
      in.setstate(Stream::failbit);
      return in;
    }
    text.push_back(traits::to_char_type(next));
  }
}
/// Reads a line.
CTC_EXPORT template <class Stream, class CharT, size_t N>
auto getline(Stream &in, basic_string<CharT, N> &text)
    -> decltype(getline(in, text, CharT('\n'))) {
  return getline(in, text, CharT('\n'));
}

} // namespace ctc

#endif
