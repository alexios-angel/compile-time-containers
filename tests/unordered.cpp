#include <ctc/unordered_map.hpp>
#include <ctc/unordered_set.hpp>

#include "check.hpp"
#include "elements.hpp"

#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>

// Up to eight elements are looked at one after the other, and more are found by
// their hash.
template <class Map> constexpr Map numbers() {
  return {{1, 10}, {2, 20}, {3, 30}};
}
template <std::size_t N> using int_map = ctc::unordered_map<int, int, N>;
template <std::size_t N>
using int_multimap = ctc::unordered_multimap<int, int, N>;
template <std::size_t N> using int_set = ctc::unordered_set<int, N>;
template <std::size_t N> using int_multiset = ctc::unordered_multiset<int, N>;
template <std::size_t N>
using text_map = ctc::unordered_map<std::string_view, int, N>;

template <class Map> constexpr bool finds_and_changes() {
  Map m = numbers<Map>();
  m[4] = 40;
  m[1] += 1;
  m.erase(2);
  m.insert({3, 99});
  m.insert_or_assign(3, 31);
  m.try_emplace(5, 50);
  m.erase(m.find(4));
  return m.size() == 3 && m.at(1) == 11 && m.at(3) == 31 && m.at(5) == 50 &&
         !m.contains(2) && m.find(4) == m.end() && m.count(1) == 1;
}
CHECK(finds_and_changes<int_map<5>>() && finds_and_changes<int_map<50>>());

CHECK(takes_a_list<int_map<5>>({{2, 20}, {1, 10}}) &&
      takes_a_list<int_multimap<5>>({{2, 20}, {2, 21}}) &&
      takes_a_list<int_set<5>>({2, 1}) &&
      takes_a_list<int_multiset<5>>({2, 2}));

template <class Map> constexpr bool is_equal_in_any_order() {
  Map a = numbers<Map>(), b{{3, 30}, {1, 10}, {2, 20}};
  const bool same = a == b && !(a != b);
  b.erase(3);
  b.emplace(4, 30);
  return same && a != b;
}
CHECK(is_equal_in_any_order<int_map<5>>() &&
      is_equal_in_any_order<int_map<50>>());
CHECK(is_equal_in_any_order<int_multimap<5>>() &&
      is_equal_in_any_order<int_multimap<50>>());

template <class Set> constexpr bool counts_equal_keys() {
  Set s{1, 2, 1};
  const bool right = s != Set{1, 2, 2} && s == Set{2, 1, 1} &&
                     s.count(1) == 2 && s.size() == 3;
  s.insert(1);
  const auto [from, upto] = s.equal_range(1);
  return right && std::distance(from, upto) == 3 && s.erase(1) == 3 &&
         s == Set{2};
}
CHECK(counts_equal_keys<int_multiset<5>>() &&
      counts_equal_keys<int_multiset<50>>());

/// They stay in the order in which they came.
template <class Set> constexpr bool keeps_the_order() {
  Set s{7, 3, 9, 1};
  s.erase(3);
  s.insert(4);
  s.insert(9);
  const int expected[]{7, 9, 1, 4};
  const int *next = expected;
  for (const int one : s) {
    if (one != *next++) {
      return false;
    }
  }
  return next == expected + 4;
}
CHECK(keeps_the_order<int_set<5>>() && keeps_the_order<int_set<50>>());

template <class Map> constexpr bool finds_texts() {
  const Map m{
      {"red", 1}, {"green", 2}, {"a text of more than eight letters", 3}};
  return m.at("green") == 2 && m.at("a text of more than eight letters") == 3 &&
         !m.contains("blue");
}
CHECK(finds_texts<text_map<5>>() && finds_texts<text_map<50>>());

/// Every element is in one of the buckets, and in the one that bucket() says.
template <class Set> constexpr bool has_buckets() {
  Set s;
  for (int i = 0; i < 5; ++i) {
    s.insert(i * 1000);
  }
  std::size_t all = 0, right = 0;
  for (std::size_t i = 0; i < s.bucket_count(); ++i) {
    all += s.bucket_size(i);
    for (auto it = s.begin(i); it != s.end(i); ++it) {
      right += s.bucket(*it) == i ? 1 : 0;
    }
  }
  return all == 5 && right == 5 && s.load_factor() <= s.max_load_factor();
}
CHECK(has_buckets<int_set<5>>() && has_buckets<int_set<50>>());

/// How many of 60 numbers are in the fullest bucket. They lie Step apart.
template <int Step> constexpr std::size_t fullest_bucket() {
  int_set<100> s;
  for (int i = 0; i < 60; ++i) {
    s.insert(i * Step);
  }
  std::size_t most = 0;
  for (std::size_t i = 0; i < s.bucket_count(); ++i) {
    most = s.bucket_size(i) > most ? s.bucket_size(i) : most;
  }
  return most;
}
CHECK(fullest_bucket<1>() == 1 && fullest_bucket<2>() == 1 &&
      fullest_bucket<4096>() == 1 && fullest_bucket<-1>() == 1);

template <class A, class = void> inline constexpr bool has_order = false;
template <class A>
inline constexpr bool
    has_order<A, decltype(void(ctc::detail::some<const A &>() <
                               ctc::detail::some<const A &>()))> = true;
static_assert(!has_order<ctc::unordered_set<int, 4>> &&
              !has_order<ctc::unordered_map<int, int, 40>>);
static_assert(
    std::is_same_v<std::iterator_traits<
                       ctc::unordered_set<int, 4>::iterator>::iterator_category,
                   std::forward_iterator_tag>);
static_assert(std::is_trivially_copyable_v<ctc::unordered_map<int, int, 40>>);
#if CTC_STANDARD > 201703L
template <class Set> constexpr Set without_some() {
  Set s{1, 2, 3, 4};
  s.erase(2);
  s.erase(4);
  return s;
}
static_assert(same_argument<without_some<ctc::unordered_set<int, 5>>(),
                            ctc::unordered_set<int, 5>{1, 3}>);
static_assert(same_argument<without_some<ctc::unordered_set<int, 50>>(),
                            ctc::unordered_set<int, 50>{1, 3}>);
template <class Set> constexpr Set without_every_third(bool never_there) {
  Set s;
  for (int i = 0; i < 40; ++i) {
    if (!never_there || i % 3 != 0) {
      s.insert(i);
    }
  }
  for (int i = 0; i < 40; i += 3) {
    s.erase(i);
  }
  return s;
}
static_assert(
    same_argument<without_every_third<ctc::unordered_multiset<int, 50>>(false),
                  without_every_third<ctc::unordered_multiset<int, 50>>(true)>);
#endif

/// Elements that own memory are copied one by one, and are found in the copy,
/// also when places were free.
template <class Map> bool finds_after_copies() {
  const auto text_of = [](int i) {
    return std::string(40, static_cast<char>('a' + i));
  };
  const auto is_right = [&](const Map &map) {
    int right = 0;
    for (int i = 0; i < 9; ++i) {
      const auto found = map.find(i);
      right += i == 0 || i == 3
                   ? found == map.end()
                   : found != map.end() && found->second == text_of(i);
    }
    return right == 9 && map.size() == 7;
  };
  Map from;
  for (int i = 0; i < 9; ++i) {
    from.emplace(i, text_of(i));
  }
  from.erase(3);
  from.erase(0);
  Map copy(from), assigned;
  assigned.emplace(77, "something else");
  assigned = from;
  if (!is_right(from) || !is_right(copy) || !is_right(assigned) ||
      copy != from) {
    return false;
  }
  Map moved(static_cast<Map &&>(copy));
  if (!is_right(moved) || !copy.empty() || copy.find(5) != copy.end()) {
    return false;
  }
  copy.emplace(5, "again");
  moved.emplace(3, text_of(3));
  swap(copy, moved);
  return copy.size() == 8 && moved.size() == 1 &&
         copy.find(3)->second == text_of(3) &&
         copy.find(8)->second == text_of(8) &&
         moved.find(5)->second == "again" && moved.find(8) == moved.end();
}
CHECK_RUNNING(finds_after_copies<ctc::unordered_map<int, std::string, 9>>());
CHECK_RUNNING(finds_after_copies<ctc::unordered_map<int, std::string, 100>>());
CHECK_RUNNING(
    finds_after_copies<ctc::unordered_multimap<int, std::string, 9>>());

// Both parts of a pair count, and so does their order.
constexpr ctc::size_t hash_of(int a, int b) {
  return ctc::hash()(ctc::pair<int, int>{a, b});
}
CHECK(hash_of(1, 2) == hash_of(1, 2) && hash_of(1, 2) != hash_of(1, 3) &&
      hash_of(1, 2) != hash_of(3, 2) && hash_of(1, 2) != hash_of(2, 1) &&
      hash_of(1, 1) != hash_of(2, 2));

int main() { return check::all(); }
