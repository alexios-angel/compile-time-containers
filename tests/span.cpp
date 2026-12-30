#include <ctc/array.hpp>
#include <ctc/span.hpp>
#include <ctc/vector.hpp>

#include "check.hpp"

#include <array>
#include <type_traits>
#include <vector>

using ctc::span;

constexpr int sum_of(span<const int> all) {
  int sum = 0;
  for (const int one : all) {
    sum += one;
  }
  return sum;
}

inline constexpr int four[] = {1, 2, 3, 4};
inline constexpr ctc::vector<int, 9> few{5, 6};

CHECK(sum_of(four) == 10 && sum_of(few) == 11 &&
      sum_of(ctc::array<int, 2>{{3, 4}}) == 7 &&
      sum_of(std::array<int, 2>{{3, 4}}) == 7 && sum_of({four + 1, 2}) == 5 &&
      sum_of({four, four + 3}) == 6 && sum_of({}) == 0);
CHECK(span(four).size() == 4 && span(four).size_bytes() == 4 * sizeof(int) &&
      span(few).size() == 2 && !span(few).empty() && span<int>().empty());
CHECK(span(four).first(2).back() == 2 && span(four).last(3).front() == 2 &&
      span(four).subspan(1)[2] == 4 && span(four).subspan(1, 2).size() == 2 &&
      span(four).subspan(4).empty());
CHECK(span(four).first<2>().back() == 2 && span(four).last<1>()[0] == 4 &&
      span(four).subspan<1>().size() == 3 &&
      span(four).subspan<1, 2>().at(1) == 3 && *span(four).rbegin() == 4 &&
      *span(four).crbegin() == 4 && *span(four).cbegin() == 1 &&
      span(four).rend() - span(four).rbegin() == 4 &&
      span(four).crend() - span(four).crbegin() == 4 &&
      span(four).cend() == span(four).end());

constexpr bool writes() {
  int all[3] = {1, 2, 3};
  span<int> some(all);
  some[1] = 7;
  span<int, 2> two = some.first<2>();
  two.front() = 5;
  span<const int> seen = two;
  return all[0] == 5 && all[1] == 7 && seen[1] == 7;
}
CHECK(writes());

static_assert(std::is_same_v<decltype(span(four)), span<const int, 4>>);
static_assert(
    std::is_same_v<decltype(span(four).first<2>()), span<const int, 2>>);
static_assert(
    std::is_same_v<decltype(span(four).subspan<1>()), span<const int, 3>>);
static_assert(sizeof(span<int, 4>) == sizeof(int *));
static_assert(std::is_trivially_copyable_v<span<int>>);
static_assert(std::is_convertible_v<std::vector<int> &, span<int>> &&
              !std::is_convertible_v<const std::vector<int> &, span<int>> &&
              !std::is_convertible_v<std::vector<int>, span<int>> &&
              std::is_convertible_v<std::vector<int>, span<const int>> &&
              std::is_convertible_v<span<int, 3>, span<const int>> &&
              !std::is_convertible_v<span<const int>, span<int>> &&
              !std::is_convertible_v<int (&)[3], span<int, 4>> &&
              !std::is_default_constructible_v<span<int, 4>>);

static bool shows_bytes() {
  unsigned short all[2] = {0x0101, 0x0202};
  const auto bytes = as_bytes(span(all));
  as_writable_bytes(span<unsigned short>(all))[0] = std::byte{1};
  return bytes.size() == 4 && bytes[2] == std::byte{2} && all[0] == 0x0101 &&
         std::is_same_v<decltype(bytes), const span<const std::byte, 4>>;
}
CHECK_RUNNING(shows_bytes());

int main() { return check::all(); }
