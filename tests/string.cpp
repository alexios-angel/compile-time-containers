#include <ctc/string.hpp>

#include "check.hpp"
#include "elements.hpp"

#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#if __cplusplus >= 202002L
#include <compare>
#include <ranges>
#endif

using S = ctc::string<16>;

template <class Change> constexpr S after(Change change) {
  S text("hello");
  change(text);
  return text;
}
#define AFTER(...) after([](S &s) { __VA_ARGS__; })

CHECK(ctc::string<5>("hello").size() == 5 && ctc::string<5>("hello").full() &&
      ctc::basic_string("hello").capacity() == 5 && S().empty());
CHECK(S(3, 'x') == "xxx" && S{3, 'x'} == "xxx" && S{'x', 'y'} == "xy" &&
      S("hello", 2) == "he" && S(std::string_view("hello"), 1, 3) == "ell");
CHECK(S("hello").c_str()[5] == '\0' && AFTER(s.pop_back()).data()[4] == '\0' &&
      AFTER(s.clear()).c_str()[0] == '\0');
CHECK(AFTER(s += " you") == "hello you" && AFTER(s += '!') == "hello!" &&
      AFTER(s += {'a', 'b'}) == "helloab" &&
      AFTER(s.push_back('!')) == "hello!");
CHECK(AFTER(s.insert(0, "> ")) == "> hello" &&
      AFTER(s.insert(0, 3, 'x')) == "xxxhello" &&
      AFTER(s.insert(5, std::string_view("abc"), 1, 1)) == "hellob");
CHECK(AFTER(s.insert(s.begin(), 3, 'x')) == "xxxhello" &&
      AFTER(s.insert(s.cbegin() + 1, 'x')) == "hxello" &&
      AFTER(s.insert(s.end(), {'x', 'y'})) == "helloxy");
CHECK(AFTER(s.replace(1, 3, "ipp")) == "hippo" &&
      AFTER(s.replace(1, 3, 5, 'x')) == "hxxxxxo" &&
      AFTER(s.replace(1, 99, "")) == "h");
CHECK(AFTER(s.replace(s.begin(), s.begin() + 1, "J")) == "Jello" &&
      AFTER(s.replace(s.begin(), s.begin() + 1, {'J', 'E'})) == "JEello");
CHECK(AFTER(s.erase(1)) == "h" && AFTER(s.erase(1, 2)) == "hlo" &&
      AFTER(s.erase()).empty() && AFTER(s.erase(s.begin())) == "ello" &&
      AFTER(s.erase(s.begin(), s.cbegin() + 2)) == "llo");
CHECK(AFTER(s.append(3, 'x').append("yz", 1).append("abc", 1, 1)) ==
          "helloxxxyb" &&
      AFTER(s.append(s.begin(), s.end())) == "hellohello");
CHECK(S("hello", 1, 2) == "el" && AFTER(s.insert(0, "abc", 1, 1)) == "bhello" &&
      AFTER(s.assign("abc", 1, 1)) == "b" &&
      AFTER(s.replace(0, 4, "abc", 1, 2)) == "bco" &&
      S("hello").compare(1, 2, "yell", 1, 2) == 0);
CHECK(AFTER(s = 'x') == "x" && AFTER(s = "what a day") == "what a day" &&
      AFTER(s = std::string_view("abc")) == "abc" &&
      AFTER(s = {'a', 'b'}) == "ab" && AFTER(s.assign(2, 'z')) == "zz");
CHECK(AFTER(s.resize(7, '.')) == "hello.." && AFTER(s.resize(2)) == "he" &&
      AFTER(s.resize(6)).back() == '\0');
CHECK(AFTER(s.resize_and_overwrite(8, [](char *p, std::size_t n) {
        p[5] = '!';
        return n - 2;
      })) == "hello!");
CHECK(AFTER(erase(s, 'l')) == "heo" &&
      AFTER(erase_if(s, [](char c) { return c > 'h'; })) == "he");
CHECK(AFTER(char out[3]{}; s.copy(out, 2, 1); s = out) == "el");

// Functions that take a view take a string, too.
constexpr ctc::size_t letters_of(ctc::string_view text) { return text.size(); }
constexpr ctc::size_t letters_of_std(std::string_view text) {
  return text.size();
}
CHECK(letters_of(S("hello")) == 5 && letters_of_std(S("hello")) == 5 &&
      letters_of("hello") == 5 && ctc::string_view(S("hello")) == "hello");
// A view of nothing may be a null pointer, and nothing is read from there.
CHECK(AFTER(s.append(ctc::string_view())) == "hello" &&
      AFTER(s.insert(1, ctc::string_view())) == "hello" &&
      AFTER(s = ctc::string_view()).empty());
// The string itself, or a part of it, can be put into it, although its letters
// move then.
CHECK(AFTER(s.insert(2, s)) == "hehellollo" &&
      AFTER(s.replace(1, 3, s)) == "hhelloo" &&
      AFTER(s.replace(1, 3, s, 1, 2)) == "helo" &&
      AFTER(s.append(s, 0, 1)) == "helloh");
CHECK(AFTER(s.replace(s.begin(), s.begin() + 1, s.begin(), s.end())) ==
          "helloello" &&
      AFTER(s.assign(s.substr(3))) == "lo" &&
      AFTER(s = s.substr(1, 2)) == "el");
CHECK(AFTER(s.replace(1, 4, s)) == "hhello" &&
      AFTER(s.replace(1, 9, s, 1, 3)) == "hell" &&
      AFTER(s.insert(5, s)) == "hellohello" &&
      AFTER(s.insert(s.begin(), s.back())) == "ohello");
CHECK(AFTER(s.replace(1, 1, s.data() + 2, 3)) == "hllollo" &&
      AFTER(s.append(s.data(), 3)) == "hellohel" &&
      AFTER(s.insert(0, s.c_str() + 3)) == "lohello");

CHECK(S("hello").find('h' + 3) == S::npos && S("hello").find('h' - 3) == 1 &&
      S("hello").find("lots", 1, 2) == 3 &&
      S("hello").find_first_of('l') == 2 && S("hello").find("") == 0);
CHECK(S("hello").find("lo") == 3 && S("hello").rfind('l') == 3 &&
      S("hello").substr(1, 3) == "ell" && S("hello").starts_with("he") &&
      S("hello").contains('e'));
CHECK(S("abc") < S("abd") && S("abc") == ctc::string<3>("abc") &&
      "abc" == S("abc") && S("abc") != "abd" &&
      S("abc") == std::string_view("abc") && S("b") > "abc");

CHECK((ctc::string<3>("abc") + "def").capacity() == 6 &&
      "def" + ctc::string<3>("abc") + 'x' == "defabcx" &&
      'x' + ctc::string<3>("abc") == "xabc");
CHECK(ctc::string<3>("abc") + ctc::string<4>("de") == "abcde" &&
      ctc::string<9>("abc") + std::string_view("de") == "abcde" &&
      ctc::make_string("abc").capacity() == 3);
CHECK(S("abcdef").substr<2, 3>() == "cde" &&
      S("abcdef").substr<2, 3>().capacity() == 3 &&
      S("abc").with_capacity<4>().capacity() == 4);

CHECK(ctc::to_string(0) == "0" && ctc::to_string(-120) == "-120" &&
      ctc::to_string(18446744073709551615ULL) == "18446744073709551615");
CHECK(ctc::to_string(-9223372036854775807LL - 1) == "-9223372036854775808" &&
      ctc::to_string(true) == "1");
CHECK(ctc::stoi("  -12x") == -12 && ctc::stoi("+7") == 7 &&
      ctc::stoi("0x1F", nullptr, 16) == 31 &&
      ctc::stoi("017", nullptr, 0) == 15 &&
      ctc::stoi("0x1F", nullptr, 0) == 31 && ctc::stoi("0x", nullptr, 0) == 0);
CHECK(ctc::stoi("2147483647") == 2147483647 &&
      ctc::stoi("-2147483648") == -2147483647 - 1 &&
      ctc::stoull("ff", nullptr, 16) == 255 &&
      ctc::stoi("zz", nullptr, 36) == 1295);
CHECK(ctc::stoll("-9223372036854775808") == -9223372036854775807LL - 1 &&
      ctc::stol("12") == 12 && ctc::stoul("12") == 12);

constexpr std::size_t letters_read(const char *text) {
  std::size_t read = 0;
  ctc::stoi(text, &read);
  return read;
}
CHECK(letters_read("42 x") == 2 && letters_read("  -42") == 5);

#if __cplusplus >= 202002L
static_assert(std::ranges::contiguous_range<S> && std::three_way_comparable<S>);
CHECK((S("a") <=> S("b")) < 0 && (S("b") <=> "a") > 0);
static_assert(same_argument<AFTER(s.clear()), S{}> &&
              same_argument<AFTER(s.replace(0, 5, "ab")), S("ab")> &&
              same_argument<AFTER(s += "abc"; s.resize(5)), S("hello")>);
static_assert(
    std::is_same_v<decltype(ctc::shrunk<S("abc")>()), ctc::string<3>>);
template <ctc::basic_string Name> constexpr auto size_of_name = Name.size();
static_assert(size_of_name<"hello"> == 5);
#endif
static_assert(
    std::is_same_v<decltype(ctc::basic_string("abc")), ctc::string<3>> &&
    std::is_trivially_copyable_v<S>);
static_assert(!std::is_convertible_v<std::string_view, S> &&
              std::is_convertible_v<const char *, S>);

bool reads_words_and_lines() {
  std::stringstream in;
  in << S("word another-") << "long-word\nline one\n\nlast";
  ctc::string<8> text;
  in >> text;
  if (text != "word" || !in) {
    return false;
  }
  in >> text; // only as much as there is room for
  std::string rest;
  std::getline(in, rest);
  if (text != "another-" || rest != "long-word") {
    return false;
  }
  getline(in, text);
  if (text != "line one" || !in) {
    return false;
  }
  getline(in, text);
  if (!text.empty() || !in) {
    return false;
  }
  getline(in, text);
  if (text != "last" || in.fail() || !in.eof()) {
    return false;
  }
  getline(in, text);
  return in.fail();
}
CHECK_RUNNING(reads_words_and_lines());

bool works_with_strings_of_std() {
  std::string other = std::string(S("ab")) + "x";
  other += S("cd");
  char buffer[8] = "abc";
  std::ostringstream out;
  out << S("written");
  return other == "abxcd" && S(buffer) == "abc" &&
         S(static_cast<const char *>(buffer)).size() == 3 &&
         S(other) == "abxcd" && out.str() == "written";
}
CHECK_RUNNING(works_with_strings_of_std());

int main() { return check::all(); }
