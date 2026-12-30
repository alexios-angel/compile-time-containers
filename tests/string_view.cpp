#include <ctc/string_view.hpp>

#include "check.hpp"

#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#if CTC_STANDARD > 201703L
#include <compare>
#endif

using V = ctc::string_view;

CHECK(V("hello").size() == 5 && V("hello").length() == 5 &&
      V("hello") == "hello" && "hello" == V("hello") && V("a") != V("b") &&
      V().empty());
CHECK(V("hello").find("lo") == 3 && V("hello").find('l') == 2 &&
      V("hello").rfind('l') == 3 && V("hello").rfind("l") == 3 &&
      V("hello").rfind("he") == 0);
CHECK(V("hello").find("") == 0 && V("hello").find("", 5) == 5 &&
      V("hello").find("", 6) == V::npos && V("hello").rfind("") == 5);
CHECK(V("hello").find("lox") == V::npos &&
      V("hello").find("hello!") == V::npos &&
      V("hello").find('l', 4) == V::npos && V("hello").rfind('l', 2) == 2);
CHECK(V("aab").find("ab") == 1 && V("hello").find("lxyz", 0, 1) == 2 &&
      V("").find('x') == V::npos && V("").rfind('x') == V::npos);
CHECK(V("hello").find_first_of("ol") == 2 &&
      V("hello").find_last_of("eh") == 1 &&
      V("hello").find_first_not_of("he") == 2 &&
      V("hello").find_last_not_of("ol") == 1);
CHECK(V("hello").find_first_of("xyz") == V::npos &&
      V("hello").find_first_of("l", 3) == 3 &&
      V("hello").find_last_of('l', 2) == 2);
CHECK(V("hello").substr(1, 3) == "ell" && V("hello").substr(5).empty() &&
      V("hello").starts_with("he") && V("hello").ends_with("lo") &&
      V("hello").ends_with('o'));
CHECK(V("hello").contains("ell") && !V("he").starts_with("hel") &&
      !V("lo").ends_with("llo"));
CHECK(V("abc") < V("abd") && V("abc") < "abcd" && "b" > V("abc") &&
      V("abc").compare("abc") == 0 && V("\xff") > V("a") &&
      V("abc").compare(1, 2, "bc") == 0);
CHECK(V("hello") == std::string_view("hello") &&
      std::string_view("hello") == V("hello") &&
      std::string_view(V("hello")) == "hello");
CHECK(*V("abc").rbegin() == 'c' && V("abc").front() == 'a' &&
      V("abc").back() == 'c' && V("abc")[1] == 'b' && V("abc").at(2) == 'c');
CHECK(ctc::u16string_view(u"abc").find(u'c') == 2 &&
      ctc::u32string_view(U"abc") == U"abc" &&
      ctc::wstring_view(L"abc") < L"abd");
CHECK(V("a\0b", 3).size() == 3 && V("a\0b", 3).find('b') == 2 &&
      V("a\0b", 3) != "a");

CHECK(V() == V() && V() == "" && V().compare("") == 0 && V() < V("a") &&
      V("ab").starts_with(V()) && V("ab").ends_with(V()) &&
      V("ab").rfind(V()) == 2);
V nothing, nothing_else; // not const, so that no compiler knows them
bool is_the_same_and_null(V a, V b) {
  const bool same = a == b && a.compare(b) == 0;
  return same && a.data() == nullptr;
}
CHECK_RUNNING(is_the_same_and_null(nothing, nothing_else));

constexpr V without_ends(V text) {
  text.remove_prefix(1);
  text.remove_suffix(2);
  return text;
}
CHECK(without_ends("hello") == "el");

constexpr std::string_view one_of(bool first, V a, std::string_view b) {
  return first ? a : b;
}
CHECK(one_of(true, "abc", "d") == "abc");

static_assert(std::is_convertible_v<V, std::string_view> &&
              !std::is_convertible_v<std::string_view, V>);
static_assert(std::is_constructible_v<V, std::string_view> &&
              std::is_constructible_v<V, std::string>);
static_assert(!std::is_convertible_v<V, std::string> &&
              std::is_constructible_v<std::string, V>);
static_assert(
    std::is_same_v<decltype(ctc::basic_string_view("x")), V> &&
    std::is_same_v<decltype(ctc::basic_string_view(std::string_view("x"))), V>);
static_assert(std::is_trivially_copyable_v<V> &&
              std::is_same_v<V::iterator, const char *>);
#if CTC_STANDARD > 201703L
CHECK((V("a") <=> V("b")) < 0 && (V("a") <=> "a") == 0);
#endif

std::string written(V text, int width, bool left) {
  std::ostringstream out;
  out.width(width);
  out.fill('.');
  if (left) {
    out << std::left;
  }
  out << text << '|';
  return out.str();
}
CHECK_RUNNING(written("abc", 8, false) == ".....abc|" &&
              written("de", 5, true) == "de...|" &&
              written("long text", 3, true) == "long text|");

bool works_with_strings_of_std() {
  const std::string text = "some text";
  return V(text) == text && text == V(text) && V(text).find("text") == 5 &&
         V(text).find('x') == 7 && V(text).compare("some") > 0 &&
         !(V(text) < "some") && V(text).substr(5) == std::string("text");
}
CHECK_RUNNING(works_with_strings_of_std());

int main() { return check::all(); }
