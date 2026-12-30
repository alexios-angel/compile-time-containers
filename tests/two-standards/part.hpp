// A program may have files of C++17 and of C++20. The linker keeps one copy of
// each function, so everything has to look the same in both.
#ifndef CTC_TESTS_TWO_STANDARDS_PART_HPP
#define CTC_TESTS_TWO_STANDARDS_PART_HPP

#include <ctc.hpp>

struct owner {
  int *value;
  explicit owner(int number) : value(new int(number)) {}
  owner(owner &&other) noexcept : value(other.value) { other.value = nullptr; }
  owner &operator=(owner &&other) noexcept {
    int *const kept = value;
    value = other.value;
    other.value = kept;
    return *this;
  }
  ~owner() { delete value; }
};

struct everything {
  ctc::array<int, 3> array{};
  ctc::vector<int, 5> vector;
  ctc::vector<owner, 5> owners;
  ctc::string<20> string;
  ctc::deque<int, 5> deque;
  ctc::list<int, 5> list;
  ctc::forward_list<int, 5> forward_list;
  ctc::set<int, 5> set;
  ctc::map<ctc::string<8>, int, 5> map;
  ctc::unordered_set<int, 5> unordered_set;
  ctc::unordered_map<ctc::string<8>, int, 20> unordered_map;
  ctc::priority_queue<int, 5> priority_queue;
  ctc::cfunction<int(int)> function;
};

/// Adds something to each container.
template <int Standard> void add(everything &all, int number);
/// Adds up what is in there.
template <int Standard> int sum(const everything &all);
template <int Standard> ctc::size_t size_of_everything();

#endif
