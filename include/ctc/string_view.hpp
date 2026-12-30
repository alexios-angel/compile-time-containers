#ifndef CTC_STRING_VIEW_HPP
#define CTC_STRING_VIEW_HPP

#include "container.hpp"
#include "text.hpp"

namespace ctc {

CTC_EXPORT template <class CharT> struct basic_string_view;

namespace detail {
struct string_view_kind;

namespace texts {

template <class CharT, class Text>
constexpr basic_string_view<CharT> view_of(const Text &text) {
  if constexpr (__is_class(Text)) {
    return {text.data(), text.size()};
  } else {
    return {text, length_of<CharT>(text)};
  }
}
/// A part of a text, for which one or two numbers follow, or as many letters
/// behind a pointer as the only number says.
template <class CharT, class Text, class First, class... More>
constexpr basic_string_view<CharT> view_of(const Text &text, First first,
                                           More... more) {
  if constexpr (__is_class(Text) || sizeof...(More) > 0) {
    return view_of<CharT>(text).substr(static_cast<size_t>(first),
                                       static_cast<size_t>(more)...);
  } else {
    return {text, static_cast<size_t>(first)};
  }
}

/// What is searched for: a text or a letter. A letter is kept here, so that
/// there is a view of it as well.
template <class CharT> struct wanted {
  CharT unit{};
  basic_string_view<CharT> text;

  constexpr wanted(CharT letter) noexcept : unit(letter), text(&unit, 1) {}
  template <class Text, class = only_texts<CharT, Text>>
  constexpr wanted(const Text &from) noexcept : text(view_of<CharT>(from)) {}
  wanted(const wanted &) = delete;
  wanted &operator=(const wanted &) = delete;
};

/// All questions that a text answers. Base has data() and size().
template <class CharT, class Base> struct questions : Base {
  using view_type = basic_string_view<CharT>;
  static constexpr size_t npos = static_cast<size_t>(-1);

  /// This text as a string_view, which only looks at it.
  constexpr view_type view() const noexcept {
    return {this->data(), this->size()};
  }
  /// To std::basic_string_view with any traits. That is found by its shape, so
  /// that its header isn't needed here.
  template <template <class, class> class View, class Traits,
            class = decltype(some<View<CharT, Traits> &>().remove_prefix(0))>
  constexpr operator View<CharT, Traits>() const noexcept {
    return View<CharT, Traits>(this->data(), this->size());
  }

  constexpr size_t length() const noexcept { return this->size(); }
  /// A part of the text. It is a view, so the text has to live longer than it.
  constexpr view_type substr(size_t from = 0, size_t count = npos) const {
    const size_t size = this->size();
    CTC_REQUIRE(from <= size, "ctc: the text ends in front of this position");
    return {
        this->data() + from,
        count < size - from ? count : size - from,
    };
  }
  constexpr view_type subview(size_t from = 0, size_t count = npos) const {
    return substr(from, count);
  }
  constexpr size_t copy(CharT *to, size_t count, size_t from = 0) const {
    const view_type part = substr(from, count);
    for (size_t i = 0; i < part.size(); ++i) {
      to[i] = part.data()[i];
    }
    return part.size();
  }

  template <class Text, class = only_texts<CharT, Text>>
  constexpr int compare(const Text &text) const {
    return difference(view(), view_of<CharT>(text));
  }
  /// Compares a part of this text with another one, which can be followed by
  /// the numbers that say which part of it is meant.
  template <class Text, class... Part, class = only_texts<CharT, Text>>
  constexpr int compare(size_t from, size_t count, const Text &text,
                        Part... part) const {
    return difference(substr(from, count), view_of<CharT>(text, part...));
  }

  /// Whether this text begins with another one.
  constexpr bool starts_with(const wanted<CharT> &start) const noexcept {
    return start.text.size() <= length() &&
           same_bytes(this->data(), start.text.data(), start.text.size());
  }
  /// Whether this text ends with another one.
  constexpr bool ends_with(const wanted<CharT> &end) const noexcept {
    return end.text.size() <= length() &&
           same_bytes(this->data() + (length() - end.text.size()),
                      end.text.data(), end.text.size());
  }
  /// Whether a text or a letter is somewhere in this one.
  constexpr bool contains(const wanted<CharT> &what) const noexcept {
    return find(what) != npos;
  }

  constexpr size_t find(const wanted<CharT> &what,
                        size_t from = 0) const noexcept {
    const size_t size = what.text.size();
    if (size == 0) {
      return from <= length() ? from : npos;
    }
    for (; (from = next_letter(what.text.data()[0], from)) != npos; ++from) {
      if (length() - from < size) {
        return npos;
      }
      if (size == 1 ||
          same_bytes(this->data() + from, what.text.data(), size)) {
        return from;
      }
    }
    return npos;
  }
  constexpr size_t rfind(const wanted<CharT> &what,
                         size_t from = npos) const noexcept {
    const size_t size = what.text.size();
    if (size > length()) {
      return npos;
    }
    const size_t last = earlier(from, length() - size);
    if (size == 0) {
      return last;
    }
    const CharT *const data = this->data();
    for (size_t at = last + 1; at > 0; --at) {
      if (data[at - 1] == what.text.data()[0] &&
          same_bytes(data + (at - 1), what.text.data(), size)) {
        return at - 1;
      }
    }
    return npos;
  }
  constexpr size_t find_first_of(const wanted<CharT> &set,
                                 size_t from = 0) const noexcept {
    return set.text.size() == 1 ? find(set, from)
                                : first_with(set.text, from, true);
  }
  constexpr size_t find_first_not_of(const wanted<CharT> &set,
                                     size_t from = 0) const noexcept {
    return first_with(set.text, from, false);
  }
  constexpr size_t find_last_of(const wanted<CharT> &set,
                                size_t from = npos) const noexcept {
    return last_with(set.text, from, true);
  }
  constexpr size_t find_last_not_of(const wanted<CharT> &set,
                                    size_t from = npos) const noexcept {
    return last_with(set.text, from, false);
  }

  constexpr size_t find(const CharT *text, size_t from, size_t size) const {
    return find(view_type(text, size), from);
  }
  constexpr size_t rfind(const CharT *text, size_t from, size_t size) const {
    return rfind(view_type(text, size), from);
  }
  constexpr size_t find_first_of(const CharT *set, size_t from,
                                 size_t size) const {
    return find_first_of(view_type(set, size), from);
  }
  constexpr size_t find_first_not_of(const CharT *set, size_t from,
                                     size_t size) const {
    return find_first_not_of(view_type(set, size), from);
  }
  constexpr size_t find_last_of(const CharT *set, size_t from,
                                size_t size) const {
    return find_last_of(view_type(set, size), from);
  }
  constexpr size_t find_last_not_of(const CharT *set, size_t from,
                                    size_t size) const {
    return find_last_not_of(view_type(set, size), from);
  }

private:
  static constexpr size_t earlier(size_t a, size_t b) { return a < b ? a : b; }
  static constexpr int difference(view_type a, view_type b) {
    const int found =
        first_difference(a.data(), b.data(), earlier(a.size(), b.size()));
    if (found != 0 || a.size() == b.size()) {
      return found;
    }
    return a.size() < b.size() ? -1 : 1;
  }
  static constexpr int first_difference(const CharT *a, const CharT *b,
                                        size_t size) {
    if constexpr (is_narrow<CharT>) {
      if (!__builtin_is_constant_evaluated()) {
        return size == 0 ? 0 : __builtin_memcmp(a, b, size);
      }
    }
    for (; size > 0; --size, ++a, ++b) {
      if (comes_first(*a, *b)) {
        return -1;
      }
      if (comes_first(*b, *a)) {
        return 1;
      }
    }
    return 0;
  }
  constexpr size_t next_letter(CharT unit, size_t from) const {
    const CharT *const here = this->data();
#if defined(__GNUC__) || defined(__clang__)
    if constexpr (is_narrow<CharT>) {
      if (!__builtin_is_constant_evaluated() && from < length()) {
        const auto *const found = static_cast<const CharT *>(texts::first_byte(
            here + from, static_cast<unsigned char>(unit), length() - from));
        return found != nullptr ? static_cast<size_t>(found - here) : npos;
      }
    }
#endif
    for (; from < length(); ++from) {
      if (here[from] == unit) {
        return from;
      }
    }
    return npos;
  }
  static constexpr bool is_in(view_type set, CharT unit) {
    for (const CharT one : set) {
      if (one == unit) {
        return true;
      }
    }
    return false;
  }
  /// The first letter that is in a set, or the first one that isn't.
  constexpr size_t first_with(view_type set, size_t from, bool in) const {
    for (; from < length(); ++from) {
      if (is_in(set, this->data()[from]) == in) {
        return from;
      }
    }
    return npos;
  }
  constexpr size_t last_with(view_type set, size_t from, bool in) const {
    for (size_t at = from < length() ? from + 1 : length(); at > 0; --at) {
      if (is_in(set, this->data()[at - 1]) == in) {
        return at - 1;
      }
    }
    return npos;
  }
};

/// Letters that are somewhere else, which is all that a view has.
template <class CharT, class Base> struct letters_elsewhere : Base {
  const CharT *data_ = nullptr;
  size_t size_ = 0;
  constexpr const CharT *data() const noexcept { return data_; }
  constexpr size_t size() const noexcept { return size_; }
  constexpr const CharT *begin() const noexcept { return data_; }
  constexpr const CharT *end() const noexcept { return data_ + size_; }
};
template <class CharT>
using view_base =
    questions<CharT,
              letters_elsewhere<
                  CharT, reversible<string_view_kind, basic_string_view<CharT>,
                                    CharT, const CharT *>>>;

/// The type of the letters of two texts that can be compared.
template <class A, class B>
using both_letters =
    when<is_same<letter_of<A>, letter_of<B>> && !is_same<letter_of<A>, void>,
         letter_of<A>>;

CTC_EXPORT template <class A, class B, class CharT = both_letters<A, B>>
constexpr bool operator==(const A &a, const B &b) {
  const basic_string_view<CharT> left = view_of<CharT>(a);
  const basic_string_view<CharT> right = view_of<CharT>(b);
  return left.size() == right.size() &&
         same_bytes(left.data(), right.data(), left.size());
}
CTC_EXPORT template <class A, class B, class CharT = both_letters<A, B>>
constexpr bool operator!=(const A &a, const B &b) {
  return !(a == b);
}
CTC_EXPORT template <class A, class B, class CharT = both_letters<A, B>>
constexpr bool operator<(const A &a, const B &b) {
  return view_of<CharT>(a).compare(b) < 0;
}
CTC_EXPORT template <class A, class B, class CharT = both_letters<A, B>>
constexpr bool operator>(const A &a, const B &b) {
  return view_of<CharT>(a).compare(b) > 0;
}
CTC_EXPORT template <class A, class B, class CharT = both_letters<A, B>>
constexpr bool operator<=(const A &a, const B &b) {
  return view_of<CharT>(a).compare(b) <= 0;
}
CTC_EXPORT template <class A, class B, class CharT = both_letters<A, B>>
constexpr bool operator>=(const A &a, const B &b) {
  return view_of<CharT>(a).compare(b) >= 0;
}
#if CTC_STANDARD > 201703L
CTC_EXPORT template <class A, class B, class CharT = both_letters<A, B>>
constexpr auto operator<=>(const A &a, const B &b) {
  return view_of<CharT>(a).compare(b) <=> 0;
}
#endif

/// Writes a text to a stream of std, with its width and its fill.
CTC_EXPORT template <class Stream, class Text, class CharT = letter_of<Text>>
auto operator<<(Stream &out, const Text &text)
    -> decltype(out.write(static_cast<const CharT *>(text.data()),
                          out.width())) {
  const auto size = static_cast<decltype(out.width())>(text.size());
  auto padding = out.width() > size ? out.width() - size : 0;
  const bool behind = (out.flags() & Stream::adjustfield) == Stream::left;
  for (; padding > 0 && !behind; --padding) {
    out.put(out.fill());
  }
  out.write(text.data(), size);
  for (; padding > 0; --padding) {
    out.put(out.fill());
  }
  out.width(0);
  return out;
}

} // namespace texts
} // namespace detail

/// std::basic_string_view, with all members of the newest standard in every
/// one. It becomes a std::basic_string_view by itself where one is needed. The
/// other way has to be written.
CTC_EXPORT template <class CharT>
struct basic_string_view : detail::texts::view_base<CharT> {
  using base = detail::texts::view_base<CharT>;

  constexpr basic_string_view() = default;
  constexpr basic_string_view(const CharT *text, size_t size) noexcept
      : base{{{}, text, size}} {}
  constexpr basic_string_view(const CharT *text)
      : base{{{}, text, detail::texts::length_of(text)}} {}
  template <class End, class = detail::when<!detail::is_whole_number<End>>>
  constexpr basic_string_view(const CharT *from, End upto)
      : base{{{}, from, static_cast<size_t>(upto - from)}} {}
  template <class Text, class = detail::texts::only_sized_texts<CharT, Text>>
  constexpr explicit basic_string_view(const Text &text)
      : base{{{}, text.data(), text.size()}} {}

  static constexpr size_t max_size() noexcept {
    return static_cast<size_t>(-1) / sizeof(CharT) / 2;
  }
  constexpr const CharT &operator[](size_t index) const {
    CTC_REQUIRE(index < this->size_,
                "ctc: there is no element with this index");
    return this->data_[index];
  }
  constexpr const CharT &at(size_t index) const { return (*this)[index]; }
  constexpr const CharT &front() const { return (*this)[0]; }
  constexpr const CharT &back() const { return (*this)[this->size_ - 1]; }
  constexpr void remove_prefix(size_t count) { *this = this->substr(count); }
  constexpr void remove_suffix(size_t count) {
    CTC_REQUIRE(count <= this->size_, "ctc: the text is shorter than this");
    this->size_ -= count;
  }
};

template <class Text>
basic_string_view(const Text &)
    -> basic_string_view<detail::texts::letter_of<Text>>;
template <class CharT>
basic_string_view(const CharT *, size_t) -> basic_string_view<CharT>;

CTC_EXPORT using string_view = basic_string_view<char>;
CTC_EXPORT using wstring_view = basic_string_view<wchar_t>;
CTC_EXPORT using u16string_view = basic_string_view<char16_t>;
CTC_EXPORT using u32string_view = basic_string_view<char32_t>;
#ifdef __cpp_char8_t
CTC_EXPORT using u8string_view = basic_string_view<char8_t>;
#endif

namespace detail {
namespace texts {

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
  const bool is_one = !text.empty() && digit_of(text.front()) < base;
  CTC_REQUIRE(is_one, "ctc: there is no number at the start of this text");
  const unsigned long long most =
      (~0ULL >> (64 - (8 * sizeof(Number)) + (has_sign ? 1 : 0))) +
      (has_sign && negative ? 1 : 0);
  unsigned long long value = 0;
  for (; !text.empty() && digit_of(text.front()) < base;
       text.remove_prefix(1)) {
    const auto digit = static_cast<unsigned long long>(digit_of(text.front()));
    const bool fits =
        value <= (most - digit) / static_cast<unsigned long long>(base);
    CTC_REQUIRE(fits, "ctc: this number is too large for its type");
    value = (value * static_cast<unsigned long long>(base)) + digit;
  }
  if (read != nullptr) {
    *read = size - text.size();
  }
  return static_cast<Number>(negative ? 0 - value : value);
}

} // namespace texts
} // namespace detail

} // namespace ctc

#endif
