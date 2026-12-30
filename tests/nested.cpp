// Containers that are elements of another one, and not the first one there.
#include <ctc/array.hpp>
#include <ctc/deque.hpp>
#include <ctc/list.hpp>
#include <ctc/map.hpp>
#include <ctc/set.hpp>
#include <ctc/stack.hpp>
#include <ctc/string.hpp>
#include <ctc/unordered_map.hpp>
#include <ctc/vector.hpp>

#include "check.hpp"

// What containers share is in a base of theirs, and goes from there to the
// container. While compiling, MSVC can't do that if the container is an element
// of an array with another index than 0. When the test runs, it can.
// refused/nested.cpp says when it has learned it.
#if defined(_MSC_VER) && !defined(__clang__)
#define CHECK_SHARED CHECK_RUNNING
#else
#define CHECK_SHARED CHECK
#endif

using text = ctc::string<8>;
using numbers = ctc::vector<int, 4>;
using chain = ctc::list<int, 4>;
using line = ctc::deque<int, 4>;
using few = ctc::set<int, 4>;
using pairs = ctc::unordered_map<int, int, 4>;
using pile = ctc::stack<int, 4>;

template <class Container, class Question>
constexpr bool ask(const Container &container, Question question) {
  ctc::vector<Container, 3> all;
  all.emplace_back();
  all.push_back(container);
  return question(static_cast<const ctc::vector<Container, 3> &>(all)[1]);
}
template <class Container, class Change>
constexpr Container after(const Container &container, Change change) {
  ctc::vector<Container, 3> all;
  all.emplace_back();
  all.push_back(container);
  change(all[1]);
  return all[1];
}
#define ASK(container, ...)                                                    \
  ask(container, [](const auto &c) { return __VA_ARGS__; })
#define AFTER(container, ...) after(container, [](auto &c) { __VA_ARGS__; })

constexpr ctc::array<ctc::string_view, 3> names{{"anna", "bob", "carl"}};
CHECK(names[1] == "bob" && names[1] < names[2] && names[1].starts_with('b') &&
      names[2].find("rl") == 2 && names[1].substr(1) == "ob");
CHECK(ASK(text("bcd"), c == "bcd" && c < text("c") && c.find('d') == 2 &&
                           c.ends_with("cd") && c.c_str()[3] == '\0'));
CHECK(AFTER(text("bcd"), c += 'e'; c.insert(0, "a"); c.erase(1, 1);
            c.append("fg"); c.replace(0, 1, "xy")) == "xycdefg");
CHECK(AFTER(text("bcd"), c.assign("e"); c.insert(c.begin(), 'f')) == "fe");
CHECK_SHARED(AFTER(text("bcd"), c.push_back('e')) == "bcde");

CHECK(ASK(numbers({1, 2}), c.size() == 2 && !c.empty() && c[1] == 2 &&
                               c.front() == 1 && c.back() == 2 &&
                               c.data()[0] == 1 && c.end() - c.begin() == 2));
CHECK(AFTER(numbers({1, 2}), c.emplace_back(4); c[0] = 7; c.pop_back();
            c.resize(3)) == numbers{7, 2, 0});
CHECK(AFTER(numbers({1, 2}), c.clear(); c = numbers{5}) == numbers{5});
CHECK_SHARED(ASK(numbers({1, 2}), c == numbers{1, 2} && c < numbers{2} &&
                                      *c.rbegin() == 2 && *c.cbegin() == 1 &&
                                      !c.full()));
CHECK_SHARED(AFTER(numbers({1, 2}), c.push_back(3); c.insert(c.begin(), 0);
                   c.erase(c.begin() + 1)) == numbers{0, 2, 3});
CHECK_SHARED(AFTER(numbers({1, 2}), c = {4, 5}; c.assign(3, c[1]); numbers d{6};
                   c.swap(d)) == numbers{6});

CHECK(AFTER(chain({1, 2}), c.emplace_back(3); c.pop_front();
            c.emplace_front(4)) == chain{4, 2, 3});
CHECK_SHARED(AFTER(chain({1, 2}), c.push_back(3); c.push_front(0)) ==
             chain{0, 1, 2, 3});
CHECK(AFTER(line({1, 2}), c.emplace_front(0); c.pop_back()) == line{0, 1});
CHECK_SHARED(AFTER(line({1, 2}), c.push_front(0)) == line{0, 1, 2});
CHECK(ASK(few({2, 1}), c.size() == 2 && *c.begin() == 1 &&
                           c.find(2) != c.end() && c.find(3) == c.end()));
CHECK_SHARED(ASK(few({2, 1}), c.contains(2) && c.count(3) == 0));
CHECK_SHARED(AFTER(few({2, 1}), c.insert(3); c.erase(1)) == few{2, 3});
CHECK_SHARED(AFTER(pairs({{1, 2}}), c[3] = 4; ++c.at(1)) ==
             pairs{{3, 4}, {1, 3}});
CHECK(AFTER(pile(), c.push(1); c.push(2)).top() == 2);

// MSVC can do everything with a container that is a member of the element. The
// value of a map is one.
template <class Map> constexpr bool grows_in_a_map() {
  Map all;
  all[1].push_back(1);
  all[2].push_back(3);
  all[2].insert(all[2].begin(), 2);
  return all[1] == numbers{1} && all[2] == numbers{2, 3};
}
CHECK(grows_in_a_map<ctc::map<int, numbers, 4>>() &&
      grows_in_a_map<ctc::unordered_map<int, numbers, 4>>());

// And so it can with a copy, which goes back to its place.
constexpr int changes_a_copy() {
  ctc::vector<numbers, 3> all{{1}, {2}};
  numbers copy = all[1];
  copy.push_back(3);
  copy.insert(copy.begin(), 4);
  all[1] = copy;
  int digits = 0;
  for (const numbers &row : all) {
    for (int number : row) {
      digits = digits * 10 + number;
    }
  }
  return digits;
}
CHECK(changes_a_copy() == 1423);

int main() { return check::all(); }
