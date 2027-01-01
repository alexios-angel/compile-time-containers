// Erasing an empty range, or putting one in, leaves all elements as they are.
#include <ctc.hpp>

#include "check.hpp"

namespace {

/// Has nothing any more once it was moved, even to itself. A std::string does
/// the same.
struct owner {
  int held = 0;

  constexpr owner() = default;
  constexpr owner(int value) : held(value) {}
  constexpr owner(const owner &) = default;
  constexpr owner(owner &&other) noexcept : held(other.held) { other.held = 0; }
  ~owner() = default;
  constexpr owner &operator=(const owner &) = default;
  constexpr owner &operator=(owner &&other) noexcept {
    held = 0;
    held = other.held;
    other.held = 0;
    return *this;
  }
  friend constexpr bool operator==(const owner &a, const owner &b) {
    return a.held == b.held;
  }
  friend constexpr bool operator<(const owner &a, const owner &b) {
    return a.held < b.held;
  }
};

template <class Row> constexpr bool keeps_all_in_a_row() {
  const Row before{1, 2, 3};
  const owner none[1]{};
  Row row = before;
  auto second = row.begin();
  ++second;
  row.erase(second, second);
  row.insert(row.begin(), none, none);
  row.insert(row.begin(), 0, owner{9});
  return row == before && erase(row, owner{9}) == 0 && row == before;
}
CHECK(keeps_all_in_a_row<ctc::vector<owner, 4>>());
CHECK(keeps_all_in_a_row<ctc::inplace_vector<owner, 4>>());
CHECK(keeps_all_in_a_row<ctc::deque<owner, 4>>());
CHECK(keeps_all_in_a_row<ctc::list<owner, 4>>());

template <class Set> constexpr bool keeps_all_keys() {
  const Set before{1, 2, 3};
  const owner none[1]{};
  Set set = before;
  set.erase(set.begin(), set.begin());
  set.insert(none, none);
  set.insert(owner{2}); // which is there already
  return set == before;
}
CHECK(keeps_all_keys<ctc::set<owner, 4>>());
CHECK(keeps_all_keys<ctc::flat_set<owner, 4>>());

template <class Map> constexpr bool keeps_all_values() {
  const Map before{{1, 1}, {2, 2}, {3, 3}};
  Map map = before;
  map.erase(map.begin(), map.begin());
  map.insert({2, 9}); // which is there already
  return map == before;
}
CHECK(keeps_all_values<ctc::map<int, owner, 4>>());
CHECK(keeps_all_values<ctc::flat_map<int, owner, 4>>());
CHECK(keeps_all_values<ctc::unordered_map<int, owner, 4>>());

} // namespace

int main() { return check::all(); }
