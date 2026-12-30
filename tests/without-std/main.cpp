// The containers work without any header of std.
#include <ctc.hpp>

constexpr int sum_of_all() {
  ctc::vector<int, 4> numbers{3, 1};
  numbers.push_back(2);
  ctc::list<int, 4> sorted(numbers.begin(), numbers.end());
  sorted.sort();
  ctc::deque<int, 4> turned{1, 2};
  turned.push_front(3);
  ctc::map<int, ctc::string<4>, 4> names{{2, "two"}, {1, "one"}};
  ctc::unordered_map<ctc::string<4>, int, 4> values{{"one", 1}, {"two", 2}};
  ctc::flat_map<int, int, 4> squares{{2, 4}, {1, 1}};
  int sum = 100 * sorted.front() + 10 * turned.front();
  for (const int number : numbers) {
    sum += number;
  }
  for (const auto &[number, name] : names) {
    sum += number + values.at(name);
  }
  for (const auto &[number, square] : squares) {
    sum += number + square;
  }
  return sum;
}
static_assert(sum_of_all() == 150);

struct owner {
  int *value;
  explicit owner(int &of) : value(&of) { ++*value; }
  owner(const owner &other) : value(other.value) { ++*value; }
  ~owner() { --*value; }
  owner &operator=(const owner &) = delete;
};

int main() {
  int alive = 0;
  int most = 0;
  {
    ctc::vector<owner, 4> owners;
    owners.emplace_back(alive);
    owners.push_back(owners[0]);
    most = alive;
  }
  const ctc::cfunction<int(int)> add = [most](int x) { return x + most; };
  const auto bytes = ctc::as_bytes(ctc::span<int>(&alive, 1));
  const bool fine = add(1) == 3 && alive == 0 && bytes.size() == sizeof(int);
  return fine && sum_of_all() == 150 ? 0 : 1;
}
