// What a text is: a pointer to letters with a terminator, or anything that has
// data() and size().
#ifndef CTC_TEXT_HPP
#define CTC_TEXT_HPP

#include "base.hpp"

/// The parts of texts are in a namespace of their own, so that only texts find
/// its operators.
namespace ctc::detail::texts {

/// The class that a stream reads as. A stringstream writes as well, and so it
/// has two classes with the name sentry.
template <class Stream>
using reader =
    typename without_reference<decltype(some<Stream &>().unget())>::type;

#if defined(__GNUC__) || defined(__clang__)
/// Where a byte is, or a null pointer. This isn't constexpr, because as C++26
/// GCC would work out the builtin while it reads the program, and add an offset
/// of the text twice.
inline const void *first_byte(const void *text, unsigned char byte,
                              size_t size) noexcept {
  return __builtin_memchr(text, byte, size);
}
#endif

template <class T>
inline constexpr bool is_narrow = is_whole_number<T> && sizeof(T) == 1;

/// Letters are ordered as if they had no sign.
template <class CharT> constexpr bool comes_first(CharT a, CharT b) {
  if constexpr (is_narrow<CharT>) {
    return static_cast<unsigned char>(a) < static_cast<unsigned char>(b);
  } else {
    return a < b;
  }
}

/// What ends a word: a blank, a tab or the end of a line.
template <class CharT> constexpr bool is_blank(CharT unit) {
  return unit == CharT(' ') || (unit >= CharT('\t') && unit <= CharT('\r'));
}

template <class CharT> constexpr size_t count_letters(const CharT *text) {
  size_t count = 0;
  while (!(text[count] == CharT())) {
    ++count;
  }
  return count;
}
template <class CharT> constexpr size_t length_of(const CharT *text) {
  if constexpr (is_same<CharT, char>) {
#if defined(__GNUC__) && !defined(__clang__)
    // It can't work out the length of every text while compiling.
    if (__builtin_is_constant_evaluated() &&
        !__builtin_constant_p(__builtin_strlen(text))) {
      return count_letters(text);
    }
#endif
    return __builtin_strlen(text);
  } else {
    return count_letters(text);
  }
}

/// The type of the letters of a text, or void for everything that isn't one.
/// The strings of std are texts, too.
template <class Text, class = void> struct letter {
  using type = void;
};
template <class CharT> struct letter<CharT *> : without_const<CharT> {};
template <class CharT, size_t M>
struct letter<CharT[M]> : without_const<CharT> {};
template <class Text>
struct letter<Text, when<is_pointer<decltype(some<const Text &>().data())>,
                         decltype(void(some<const Text &>().size()))>>
    : without_reference<decltype(*some<const Text &>().data())> {};
template <class Text> using letter_of = typename letter<Text>::type;

template <class CharT, class Text>
using only_texts = when<is_same<letter_of<Text>, CharT>>;
/// Texts that know their size, and so aren't pointers.
template <class CharT, class Text>
using only_sized_texts =
    when<__is_class(Text) && is_same<letter_of<Text>, CharT>>;

} // namespace ctc::detail::texts

#endif
