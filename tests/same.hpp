// Runs the same random operations on a container of ctc and on the one of std,
// and compares everything that can be seen. A row is one container's life: a
// few dozen operations, chosen by its number. Its digest is one number made
// from all contents, positions and results. Rows run while compiling too, where
// std's container answers at run time.
#ifndef CTC_TESTS_SAME_HPP
#define CTC_TESTS_SAME_HPP

#include <ctc/base.hpp> // CTC_STANDARD

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <string_view>
#include <type_traits>
#include <utility>

namespace same {

using u64 = unsigned long long;

constexpr unsigned capacity = 16, steps = 24;

struct random {
  u64 state;
  constexpr explicit random(u64 seed)
      : state(seed * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull) {}
  constexpr unsigned below(unsigned n) {
    state = state * 6364136223846793005ull + 1442695040888963407ull;
    return static_cast<unsigned>((state >> 33) % n);
  }
  constexpr int value() { return static_cast<int>(below(9)); }
};

// An element whose value lives on the heap, so that a leak, a double
// destruction or a use after a move is seen at once.
struct heavy {
  int *place;
  heavy() : place(new int(0)) {}
  heavy(int value) : place(new int(value)) {}
  heavy(const heavy &other) : place(new int(*other.place)) {}
  heavy(heavy &&other) noexcept : place(other.place) { other.place = nullptr; }
  heavy &operator=(const heavy &other) {
    heavy copy(other);
    std::swap(place, copy.place);
    return *this;
  }
  heavy &operator=(heavy &&other) noexcept {
    std::swap(place, other.place);
    return *this;
  }
  ~heavy() { delete place; }
  friend bool operator==(const heavy &a, const heavy &b) {
    return *a.place == *b.place;
  }
  friend bool operator!=(const heavy &a, const heavy &b) {
    return *a.place != *b.place;
  }
  friend bool operator<(const heavy &a, const heavy &b) {
    return *a.place < *b.place;
  }
};

// for the unordered ones of std
struct hash_of {
  std::size_t operator()(int value) const {
    return static_cast<std::size_t>(value) * 7;
  }
  std::size_t operator()(const heavy &value) const {
    return static_cast<std::size_t>(*value.place) * 7;
  }
};

constexpr u64 number(int value) { return static_cast<u64>(value) + 1000; }
constexpr u64 number(char value) { return static_cast<u64>(value) + 7; }
inline u64 number(const heavy &value) {
  return static_cast<u64>(*value.place) + 1000;
}
template <class P>
constexpr auto number(const P &pair)
    -> decltype(number(pair.first) + number(pair.second)) {
  return number(pair.first) * 31 + number(pair.second);
}

struct digest {
  u64 value = 14695981039346656037ull;
  constexpr void add(u64 more) {
    value = (value ^ more) * 1099511628211ull;
    value ^= value >> 29;
  }
  template <class C> constexpr void contents(const C &c) {
    u64 count = 0;
    for (const auto &element : c) {
      add(number(element));
      ++count;
    }
    add(count);
  }
  // for containers without an order
  template <class C> constexpr void crowd(const C &c) {
    u64 count = 0, sum = 0;
    for (const auto &element : c) {
      digest one{};
      one.add(number(element));
      sum += one.value;
      ++count;
    }
    add(sum);
    add(count);
  }
  template <class C> constexpr void comparison(const C &a, const C &b) {
    add(static_cast<u64>(a == b) + 2 * static_cast<u64>(a != b) +
        4 * static_cast<u64>(a < b) + 8 * static_cast<u64>(a <= b) +
        16 * static_cast<u64>(a > b) + 32 * static_cast<u64>(a >= b));
  }
};

struct small_first {
  template <class T> constexpr bool operator()(const T &a, const T &b) const {
    return a < b;
  }
};
struct big_first {
  template <class T> constexpr bool operator()(const T &a, const T &b) const {
    return b < a;
  }
};
struct same_parity {
  template <class T> constexpr bool operator()(const T &a, const T &b) const {
    return number(a) % 2 == number(b) % 2;
  }
};
struct is_even {
  template <class T> constexpr bool operator()(const T &a) const {
    return number(a) % 2 == 0;
  }
};

struct pool {
  int values[8];
  constexpr explicit pool(random &r)
      : values{r.value(), r.value(), r.value(), r.value(),
               r.value(), r.value(), r.value(), r.value()} {}
};

constexpr unsigned least(unsigned a, unsigned b) { return a < b ? a : b; }

template <class C> constexpr auto at(C &c, unsigned index) {
  return std::next(c.begin(), static_cast<typename C::difference_type>(index));
}
template <class C, class I> constexpr u64 where(const C &c, I it) {
  return static_cast<u64>(
      std::distance(c.begin(), typename C::const_iterator(it)));
}

// what vector, deque and list have in common
template <class C>
constexpr bool common_operation(unsigned what, C &a, C &b, random &r,
                                digest &d) {
  using T = typename C::value_type;
  const unsigned size = static_cast<unsigned>(a.size()), room = capacity - size,
                 many = r.below(least(room, 3) + 1), i = r.below(size + 1);
  const pool from(r);
  const T value(r.value());
  switch (what) {
  case 0:
    if (room) {
      a.push_back(value);
    }
    return true;
  case 1:
    if (room) {
      a.push_back(T(from.values[0]));
    }
    return true;
  case 2:
    if (room) {
      d.add(number(a.emplace_back(from.values[0])));
    }
    return true;
  case 3:
    if (size) {
      a.pop_back();
    }
    return true;
  case 4:
    if (room) {
      d.add(where(a, a.insert(at(a, i), value)));
    }
    return true;
  case 5:
    if (room) {
      d.add(where(a, a.insert(at(a, i), T(from.values[1]))));
    }
    return true;
  case 6:
    d.add(where(a, a.insert(at(a, i), many, value)));
    return true;
  case 7:
    d.add(where(a, a.insert(at(a, i), from.values, from.values + many)));
    return true;
  case 8:
    if (room > 2) {
      d.add(where(a, a.insert(at(a, i), {T(from.values[0]), T(from.values[1]),
                                         T(from.values[2])})));
    }
    return true;
  case 9:
    if (room) {
      d.add(where(a, a.emplace(at(a, i), from.values[2])));
    }
    return true;
  case 10:
    if (i < size) {
      d.add(where(a, a.erase(at(a, i))));
    }
    return true;
  case 11: {
    const unsigned last = i + r.below(size - i + 1);
    d.add(where(a, a.erase(at(a, i), at(a, last))));
    return true;
  }
  case 12:
    a.resize(r.below(capacity + 1));
    return true;
  case 13:
    a.resize(r.below(capacity + 1), value);
    return true;
  case 14:
    a.assign(r.below(capacity + 1), value);
    return true;
  case 15:
    a.assign(from.values, from.values + r.below(9));
    return true;
  case 16:
    a.assign({T(from.values[0]), T(from.values[1])});
    return true;
  case 17:
    a.clear();
    return true;
  case 18:
    a.swap(b);
    return true;
  case 19:
    b = a;
    return true;
  case 20:
    a = std::move(b);
    b.clear();
    return true;
  case 21:
    a = {T(from.values[0]), T(from.values[1]), T(from.values[2])};
    return true;
  case 22:
    d.comparison(a, b);
    return true;
  case 23: {
    C copy(a);
    C moved(std::move(copy));
    d.contents(moved);
    d.contents(C(from.values, from.values + r.below(9)));
    d.contents(C(many, value));
    d.contents(C{T(from.values[3]), T(from.values[4])});
    return true;
  }
  case 24:
    if (size) {
      d.add(number(a.front()) * 3 + number(a.back()));
    }
    for (auto it = a.rbegin(); it != a.rend(); ++it) {
      d.add(number(*it));
    }
    for (auto it = a.crbegin(); it != a.crend(); ++it) {
      d.add(number(*it));
    }
    return true;
  case 25:
    // an element of the container itself is a valid argument
    if (room && size) {
      a.push_back(*at(a, r.below(size)));
    }
    return true;
  case 26:
    if (room && size) {
      a.insert(at(a, i), *at(a, r.below(size)));
    }
    return true;
  case 27:
    swap(a, b);
    d.contents(b);
    return true;
#if CTC_STANDARD > 201703L
  case 28:
    d.add(erase_if(a, is_even{}));
    return true;
  case 29:
    d.add(erase(a, value));
    return true;
#endif
  default:
    return false;
  }
}

template <class C>
constexpr bool front_operation(unsigned what, C &a, random &r, digest &d) {
  using T = typename C::value_type;
  const unsigned size = static_cast<unsigned>(a.size());
  const T value(r.value());
  const bool room = size < capacity;
  switch (what) {
  case 0:
    if (room) {
      a.push_front(value);
    }
    return true;
  case 1:
    if (room) {
      a.push_front(T(r.value()));
    }
    return true;
  case 2:
    if (room) {
      d.add(number(a.emplace_front(r.value())));
    }
    return true;
  case 3:
    if (size) {
      a.pop_front();
    }
    return true;
  case 4:
    if (room && size) {
      a.push_front(*at(a, r.below(size)));
    }
    return true;
  default:
    return false;
  }
}

template <class C> constexpr void random_access(const C &c, digest &d) {
  for (unsigned i = 0; i < c.size(); ++i) {
    d.add(number(c[i]) + number(c.at(i)) +
          number(c.begin()[static_cast<typename C::difference_type>(i)]));
  }
  d.add(static_cast<u64>(c.end() - c.begin()));
  d.add(static_cast<u64>(c.begin() <= c.end()) +
        static_cast<u64>(c.end() - 0 > c.begin()) * 2);
}

struct vector_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    C a{}, b{};
    for (unsigned step = 0; step < steps; ++step) {
      if (!common_operation(r.below(31), a, b, r, d)) {
        random_access(a, d);
        if (a.size()) {
          d.add(number(*a.data()) + number(*(a.data() + a.size() - 1)));
        }
      }
      d.contents(a);
    }
    return d.value;
  }
};

struct deque_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    C a{}, b{};
    for (unsigned step = 0; step < steps; ++step) {
      const unsigned what = r.below(44);
      if (what < 30 ? !common_operation(what, a, b, r, d)
                    : !front_operation((what - 30) % 7, a, r, d)) {
        random_access(a, d);
      }
      d.contents(a);
    }
    return d.value;
  }
};

template <class C>
constexpr void list_operation(unsigned what, C &a, C &b, random &r, digest &d) {
  using T = typename C::value_type;
  const unsigned size = static_cast<unsigned>(a.size()),
                 other = static_cast<unsigned>(b.size()), i = r.below(size + 1);
  const bool fits = size + other <= capacity;
  switch (what) {
  case 0:
    a.sort();
    break;
  case 1:
    a.sort(big_first{});
    break;
  case 2:
    a.unique();
    break;
  case 3:
    a.unique(same_parity{});
    break;
  case 4:
    a.reverse();
    break;
  case 5:
    a.remove(T(r.value()));
    break;
  case 6:
    a.remove_if(is_even{});
    break;
  case 7:
    a.sort();
    b.sort();
    if (fits) {
      a.merge(b);
    }
    d.contents(b);
    break;
  case 8:
    a.sort(big_first{});
    b.sort(big_first{});
    if (fits) {
      a.merge(b, big_first{});
    }
    break;
  case 9:
    if (fits) {
      a.splice(at(a, i), b);
    }
    d.contents(b);
    break;
  case 10:
    if (size < capacity && other) {
      a.splice(at(a, i), b, at(b, r.below(other)));
    }
    d.contents(b);
    break;
  case 11:
    if (size) {
      a.splice(at(a, i), a, at(a, r.below(size)));
    }
    break;
  case 12: {
    const unsigned first = r.below(other + 1),
                   last = first +
                          r.below(least(other - first, capacity - size) + 1);
    a.splice(at(a, i), b, at(b, first), at(b, last));
    d.contents(b);
    break;
  }
  default:
    for (auto it = a.end(); it != a.begin();) {
      d.add(number(*--it));
    }
    break;
  }
}

struct list_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    C a{}, b{};
    for (unsigned step = 0; step < steps; ++step) {
      const unsigned what = r.below(56);
      if (what < 30) {
        common_operation(what, a, b, r, d);
      } else if (what < 38) {
        front_operation(what - 30, a, r, d);
      } else {
        list_operation((what - 38) % 14, a, b, r, d);
      }
      d.contents(a);
    }
    return d.value;
  }
};

template <class C>
constexpr void forward_operation(unsigned what, C &a, C &b, random &r,
                                 digest &d) {
  using T = typename C::value_type;
  const unsigned size = static_cast<unsigned>(where(a, a.end())),
                 other = static_cast<unsigned>(where(b, b.end())),
                 room = capacity - size, many = r.below(least(room, 3) + 1);
  const auto before =
      std::next(a.before_begin(),
                static_cast<typename C::difference_type>(r.below(size + 1)));
  const pool from(r);
  const T value(r.value());
  switch (what) {
  case 0:
    if (room) {
      a.push_front(value);
    }
    break;
  case 1:
    if (room) {
      a.push_front(T(from.values[0]));
    }
    break;
  case 2:
    if (room) {
      d.add(number(a.emplace_front(from.values[0])));
    }
    break;
  case 3:
    if (size) {
      a.pop_front();
    }
    break;
  case 4:
    if (room) {
      d.add(where(a, a.insert_after(before, value)));
    }
    break;
  case 5:
    if (room) {
      d.add(where(a, a.insert_after(before, T(from.values[1]))));
    }
    break;
  case 6:
    if (many) {
      d.add(where(a, a.insert_after(before, many, value)));
    }
    break;
  case 7:
    if (many) {
      d.add(where(a, a.insert_after(before, from.values, from.values + many)));
    }
    break;
  case 8:
    if (room > 1) {
      d.add(where(
          a, a.insert_after(before, {T(from.values[0]), T(from.values[1])})));
    }
    break;
  case 9:
    if (room) {
      d.add(where(a, a.emplace_after(before, from.values[2])));
    }
    break;
  case 10:
    if (std::next(before) != a.end()) {
      d.add(where(a, a.erase_after(before)));
    }
    break;
  case 11:
    d.add(where(a, a.erase_after(before, a.end())));
    break;
  case 12:
    a.resize(r.below(capacity + 1));
    break;
  case 13:
    a.resize(r.below(capacity + 1), value);
    break;
  case 14:
    a.assign(r.below(capacity + 1), value);
    break;
  case 15:
    a.assign(from.values, from.values + r.below(9));
    break;
  case 16:
    a.assign({T(from.values[0]), T(from.values[1])});
    break;
  case 17:
    a.clear();
    break;
  case 18:
    a.swap(b);
    break;
  case 19:
    b = a;
    break;
  case 20:
    a = std::move(b);
    b.clear();
    break;
  case 21:
    a = {T(from.values[0]), T(from.values[1]), T(from.values[2])};
    break;
  case 22:
    d.comparison(a, b);
    break;
  case 23:
    a.sort();
    break;
  case 24:
    a.sort(big_first{});
    break;
  case 25:
    a.unique();
    break;
  case 26:
    a.reverse();
    break;
  case 27:
    a.remove(value);
    break;
  case 28:
    a.remove_if(is_even{});
    break;
  case 29:
    a.sort();
    b.sort();
    if (size + other <= capacity) {
      a.merge(b);
    }
    d.contents(b);
    break;
  case 30:
    if (size + other <= capacity) {
      a.splice_after(before, b);
    }
    d.contents(b);
    break;
  case 31:
    if (room && other) {
      a.splice_after(before, b, b.before_begin());
    }
    d.contents(b);
    break;
  case 32: {
    C copy(a);
    C moved(std::move(copy));
    d.contents(moved);
    d.contents(C(from.values, from.values + r.below(9)));
    d.contents(C(many, value));
    break;
  }
  default:
    if (size) {
      d.add(number(a.front()));
    }
    break;
  }
}

struct forward_list_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    C a{}, b{};
    for (unsigned step = 0; step < steps; ++step) {
      forward_operation(r.below(34), a, b, r, d);
      d.contents(a);
    }
    return d.value;
  }
};

constexpr int sign(int value) { return (value > 0) - (value < 0); }

struct words {
  char text[4];
  unsigned size;
  constexpr explicit words(random &r)
      : text{letter(r), letter(r), letter(r), '\0'}, size(r.below(4)) {
    text[size] = '\0';
  }
  static constexpr char letter(random &r) {
    return static_cast<char>('a' + r.below(3));
  }
  template <class View> constexpr operator View() const { return {text, size}; }
};
// The view that a string takes as an argument.
template <class C> struct view_of {
  using type = std::string_view;
};

template <class C>
constexpr void string_change(unsigned what, C &a, C &b, random &r, digest &d) {
  const unsigned size = static_cast<unsigned>(a.size()), i = r.below(size + 1),
                 count = r.below(6);
  const words word(r);
  const typename view_of<C>::type view = word;
  const char letter = words::letter(r);
  const unsigned room = capacity - size, gone = least(count, size - i);
  switch (what) {
  case 0:
    if (room) {
      a.push_back(letter);
    }
    break;
  case 1:
    if (size) {
      a.pop_back();
    }
    break;
  case 2:
    if (room >= view.size()) {
      a.append(view);
    }
    break;
  case 3:
    if (room >= view.size()) {
      a.append(word.text);
    }
    break;
  case 4:
    if (room >= count) {
      a.append(count, letter);
    }
    break;
  case 5:
    if (room >= view.size()) {
      a += word.text;
    }
    break;
  case 6:
    if (room) {
      a += letter;
    }
    break;
  case 7:
    if (room >= view.size()) {
      a.insert(i, view);
    }
    break;
  case 8:
    if (room >= view.size()) {
      a.insert(i, word.text);
    }
    break;
  case 9:
    if (room >= count) {
      a.insert(i, count, letter);
    }
    break;
  case 10:
    if (room) {
      d.add(where(a, a.insert(at(a, i), letter)));
    }
    break;
  case 11:
    a.erase(i, count);
    break;
  case 12:
    if (i < size) {
      d.add(where(a, a.erase(at(a, i))));
    }
    break;
  case 13:
    d.add(where(a, a.erase(at(a, i), at(a, i + gone))));
    break;
  case 14:
    if (room + gone >= view.size()) {
      a.replace(i, count, view);
    }
    break;
  case 15:
    if (room + gone >= 2) {
      a.replace(i, count, 2, letter);
    }
    break;
  case 16:
    if (room + gone >= view.size()) {
      a.replace(at(a, i), at(a, i + gone), word.text);
    }
    break;
  case 17:
    a.resize(r.below(capacity + 1));
    break;
  case 18:
    a.resize(r.below(capacity + 1), letter);
    break;
  case 19:
    a.assign(view);
    break;
  case 20:
    a.assign(count, letter);
    break;
  case 21:
    a = word.text;
    break;
  case 22:
    a = letter;
    break;
  case 23:
    a.clear();
    break;
  case 24:
    a.swap(b);
    break;
  case 25:
    b = a;
    break;
  case 26:
    if (size + b.size() <= capacity) {
      a += b;
    }
    break;
  case 27:
    if (size * 2 <= capacity) {
      a.append(a);
    }
    break;
  case 28:
    if (size * 2 <= capacity) {
      a.insert(i, a);
    }
    break;
  case 29: {
    char copied[8]{};
    d.add(a.copy(copied, 7, i));
    for (char c : copied) {
      d.add(number(c));
    }
    break;
  }
  default:
    if (room >= view.size()) {
      a.append(view.begin(), view.end());
    }
    break;
  }
}

template <class C>
constexpr void string_question(unsigned what, const C &a, const C &b, random &r,
                               digest &d) {
  const unsigned size = static_cast<unsigned>(a.size()), i = r.below(size + 1),
                 count = r.below(6), from = r.below(size + 3);
  const words word(r);
  const typename view_of<C>::type view = word;
  const char letter = words::letter(r);
  switch (what) {
  case 0:
    d.add(a.find(view, from));
    break;
  case 1:
    d.add(a.find(word.text) + 3 * a.find(letter, from));
    break;
  case 2:
    d.add(a.rfind(view, from));
    break;
  case 3:
    d.add(a.rfind(word.text) + 3 * a.rfind(letter, from));
    break;
  case 4:
    d.add(a.find_first_of(view, from) + 3 * a.find_first_of(letter));
    break;
  case 5:
    d.add(a.find_last_of(view, from) + 3 * a.find_last_of(word.text));
    break;
  case 6:
    d.add(a.find_first_not_of(view, from) + 3 * a.find_first_not_of(letter));
    break;
  case 7:
    d.add(a.find_last_not_of(view, from) + 3 * a.find_last_not_of(word.text));
    break;
  case 8:
    d.add(static_cast<u64>(sign(a.compare(view)) + 3 * sign(a.compare(b))));
    break;
  case 9:
    d.add(static_cast<u64>(sign(a.compare(i, count, view)) +
                           3 * sign(a.compare(word.text))));
    break;
  case 10:
    d.comparison(a, b);
    break;
  case 11:
    d.add(static_cast<u64>(a == word.text) +
          2 * static_cast<u64>(a < word.text) +
          4 * static_cast<u64>(word.text == a) +
          8 * static_cast<u64>(word.text >= a));
    break;
  case 12:
    d.contents(a.substr(i, count));
    break;
  case 13: {
    typename view_of<C>::type seen = a;
    d.add(seen.size() + static_cast<u64>(a.c_str()[size] == '\0') + a.length());
    break;
  }
#if CTC_STANDARD > 201703L
  case 14:
    d.add(static_cast<u64>(a.starts_with(view)) +
          2 * static_cast<u64>(a.starts_with(letter)) +
          4 * static_cast<u64>(a.starts_with(word.text)));
    break;
  case 15:
    d.add(static_cast<u64>(a.ends_with(view)) +
          2 * static_cast<u64>(a.ends_with(letter)) +
          4 * static_cast<u64>(a.ends_with(word.text)));
    break;
#endif
  default:
    random_access(a, d);
    break;
  }
}

struct string_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    C a{}, b{};
    for (unsigned step = 0; step < steps; ++step) {
      string_change(r.below(31), a, b, r, d);
      d.contents(a);
      string_question(r.below(18), a, b, r, d);
      d.add(static_cast<u64>(a.c_str()[a.size()] == '\0'));
    }
    return d.value;
  }
};

struct array_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    C a{}, b{};
    for (unsigned step = 0; step < steps; ++step) {
      const unsigned i = r.below(static_cast<unsigned>(a.size()));
      switch (r.below(8)) {
      case 0:
        a.fill(typename C::value_type(r.value()));
        break;
      case 1:
        a[i] = typename C::value_type(r.value());
        break;
      case 2:
        a.swap(b);
        break;
      case 3:
        b = a;
        break;
      case 4:
        d.comparison(a, b);
        break;
      case 5:
        a.at(i) = typename C::value_type(r.value());
        break;
      case 6:
        for (auto it = a.rbegin(); it != a.rend(); ++it) {
          d.add(number(*it));
        }
        d.add(number(*a.data()) + number(a.front()) + number(a.back()));
        break;
      default:
        random_access(a, d);
        break;
      }
      d.contents(a);
    }
    return d.value;
  }
};

struct bitset_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    C a{}, b(seed * 0x9E3779B97F4A7C15ull);
    for (unsigned step = 0; step < steps; ++step) {
      const unsigned i = r.below(static_cast<unsigned>(a.size())),
                     shift = r.below(static_cast<unsigned>(a.size()) + 5);
      switch (r.below(20)) {
      case 0:
        a.set(i);
        break;
      case 1:
        a.set(i, r.below(2) == 1);
        break;
      case 2:
        a.reset(i);
        break;
      case 3:
        a.flip(i);
        break;
      case 4:
        a.flip();
        break;
      case 5:
        a &= b;
        break;
      case 6:
        a |= b;
        break;
      case 7:
        a ^= b;
        break;
      case 8:
        a <<= shift;
        break;
      case 9:
        a >>= shift;
        break;
      case 10:
        b = (a << 1) | (b >> 3);
        break;
      case 11:
        b = ~a;
        break;
      case 12:
        a = (a & b) ^ a;
        break;
      case 13:
        a[i] = true;
        break;
      case 14:
        a[i].flip();
        break;
      case 15:
        a[i] = b[shift % a.size()];
        break;
      case 16:
        d.add(static_cast<u64>(a == b) + 2 * static_cast<u64>(a != b));
        break;
      case 17:
        a.set();
        if (r.below(3)) {
          a.reset();
        }
        break;
      case 18:
        a = C(r.below(1u << 30));
        break;
      default: {
        const auto text = a.to_string();
        for (char c : text) {
          d.add(number(c));
        }
        break;
      }
      }
      for (unsigned k = 0; k < a.size(); ++k) {
        d.add(static_cast<u64>(a.test(k)) + 2 * static_cast<u64>(a[k]));
      }
      d.add(a.count() * 8 + static_cast<u64>(a.any()) +
            2 * static_cast<u64>(a.none()) + 4 * static_cast<u64>(a.all()));
      if ((a >> 60).none()) {
        d.add(a.to_ullong());
      }
    }
    return d.value;
  }
};

// what the ordered and the unordered ones have in common
template <class C>
constexpr typename C::value_type element(int key, int value) {
  using V = typename C::value_type;
  if constexpr (std::is_same_v<typename C::key_type, V>) {
    static_cast<void>(value);
    return V(key);
  } else {
    return V{typename C::key_type(key), typename C::mapped_type(value)};
  }
}

struct chosen {
  bool ordered, multi, map;
};

/// The first element with a key. If there are several, find() may give any of
/// them, and the libraries don't agree which one.
template <chosen const &Kind, class C>
constexpr auto first_of(C &a, const typename C::key_type &key) {
  if constexpr (Kind.multi && Kind.ordered) {
    return a.find(key) == a.end() ? a.end() : a.lower_bound(key);
  } else {
    return a.find(key);
  }
}

template <chosen const &Kind, class C>
constexpr void associative_operation(unsigned what, C &a, C &b, random &r,
                                     digest &d) {
  const unsigned size = static_cast<unsigned>(a.size());
  const int key = static_cast<int>(r.below(24));
  // which of several equal keys is meant is open in the unordered ones, so
  // there equal keys have equal values
  const int value = Kind.multi && !Kind.ordered ? key * 3 : r.value();
  const bool room = size < capacity;
  const auto note = [&](auto it) {
    if constexpr (Kind.ordered) {
      d.add(where(a, it));
    } else {
      d.add(typename C::const_iterator(it) == a.cend() ? 1 : number(*it));
    }
  };
  const auto result = [&](auto answer) {
    if constexpr (Kind.multi) {
      note(answer);
    } else {
      note(answer.first);
      d.add(static_cast<u64>(answer.second));
    }
  };
  switch (what) {
  case 0:
  case 1:
  case 2:
    if (room) {
      result(a.insert(element<C>(key, value)));
    }
    break;
  case 3:
    if (room) {
      const auto one = element<C>(key, value);
      result(a.insert(one));
    }
    break;
  case 4:
    if (room) {
      if constexpr (Kind.map) {
        result(a.emplace(key, value));
      } else {
        result(a.emplace(key));
      }
    }
    break;
  case 5:
    if (room && !(Kind.multi && Kind.map)) {
      note(a.insert(at(static_cast<const C &>(a), r.below(size + 1)),
                    element<C>(key, value)));
    }
    break;
  case 6:
    if (size + 3 <= capacity) {
      a.insert({element<C>(key, value), element<C>(key + 30, value),
                element<C>(key + 1,
                           Kind.multi && !Kind.ordered ? key * 3 + 3 : value)});
    }
    break;
  case 7:
    if (size + 2 <= capacity) {
      const typename C::value_type some[2]{element<C>(key + 5, key * 3 + 15),
                                           element<C>(key, key * 3)};
      a.insert(some, some + 2);
    }
    break;
  case 8:
  case 9:
    d.add(a.erase(typename C::key_type(key)));
    break;
  case 10:
    if (size && Kind.ordered) {
      note(a.erase(at(a, r.below(size))));
    }
    break;
  case 11: {
    const auto found = first_of<Kind>(a, typename C::key_type(key));
    if (found != a.end()) {
      a.erase(found);
    }
    break;
  }
  case 12:
    if constexpr (Kind.ordered) {
      const unsigned first = r.below(size + 1),
                     last = first + r.below(least(size - first, 3) + 1);
      note(a.erase(at(static_cast<const C &>(a), first),
                   at(static_cast<const C &>(a), last)));
    }
    break;
  case 13:
    a.swap(b);
    break;
  case 14:
    b = a;
    break;
  case 15:
    a = std::move(b);
    b.clear();
    break;
  case 16:
    d.add(static_cast<u64>(a == b) + 2 * static_cast<u64>(a != b));
    break;
  case 17:
    if (r.below(3) == 0) {
      a.clear();
    }
    break;
  case 18: {
    C copy(a);
    C moved(std::move(copy));
    d.add(static_cast<u64>(moved == a));
    C from{element<C>(key, value), element<C>(key + 40, value)};
    d.add(from.size());
    C range(from.begin(), from.end());
    d.add(static_cast<u64>(range == from));
    break;
  }
#if CTC_STANDARD > 201703L
  case 19:
    if (r.below(2)) {
      d.add(erase_if(a, [](const auto &one) { return number(one) % 5 == 0; }));
    }
    break;
#endif
  default: {
    const auto &k = a;
    note(first_of<Kind>(k, typename C::key_type(key)));
    d.add(static_cast<u64>(k.find(typename C::key_type(key)) == k.end()));
    d.add(k.count(typename C::key_type(key)));
    const auto [first, last] = k.equal_range(typename C::key_type(key));
    d.add(static_cast<u64>(std::distance(first, last)));
    if constexpr (Kind.ordered) {
      note(k.lower_bound(typename C::key_type(key)));
      note(k.upper_bound(typename C::key_type(key)));
    }
    break;
  }
  }
}

template <class C>
constexpr void map_operation(unsigned what, C &a, random &r, digest &d) {
  const int key = static_cast<int>(r.below(24)), value = r.value();
  const typename C::key_type wanted(key);
  const bool found = a.find(wanted) != a.end(), room = a.size() < capacity;
  switch (what) {
  case 0:
    if (room || found) {
      a[wanted] = typename C::mapped_type(value);
    }
    break;
  case 1:
    if (room || found) {
      d.add(number(a[typename C::key_type(key)]));
    }
    break;
  case 2:
    if (room) {
      const auto answer = a.try_emplace(wanted, value);
      d.add(number((*answer.first).second) * 2 +
            static_cast<u64>(answer.second));
    }
    break;
  case 3:
    if (room || found) {
      const auto answer = a.insert_or_assign(wanted, value);
      d.add(number((*answer.first).second) * 2 +
            static_cast<u64>(answer.second));
    }
    break;
  default:
    if (found) {
      d.add(number(a.at(wanted)) +
            number(static_cast<const C &>(a).at(wanted)));
    }
    break;
  }
}

template <chosen const &Kind> struct associative_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    C a{}, b{};
    for (unsigned step = 0; step < steps; ++step) {
      const unsigned what = r.below(Kind.map && !Kind.multi ? 32 : 23);
      if constexpr (Kind.map && !Kind.multi) {
        if (what >= 23) {
          map_operation((what - 23) % 5, a, r, d);
        }
      }
      if (what < 23) {
        associative_operation<Kind>(what, a, b, r, d);
      }
      if constexpr (Kind.ordered) {
        d.contents(a);
        if (what == 16) {
          d.comparison(a, b);
        }
        if (what == 20) {
          for (auto it = a.rbegin(); it != a.rend(); ++it) {
            d.add(number(*it));
          }
        }
      } else {
        d.crowd(a);
      }
    }
    return d.value;
  }
};

inline constexpr chosen set_kind{true, false, false},
    multiset_kind{true, true, false}, map_kind{true, false, true},
    multimap_kind{true, true, true};
inline constexpr chosen unordered_set_kind{false, false, false},
    unordered_multiset_kind{false, true, false},
    unordered_map_kind{false, false, true},
    unordered_multimap_kind{false, true, true};

struct stack_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    C a{}, b{};
    for (unsigned step = 0; step < steps; ++step) {
      switch (r.below(8)) {
      case 0:
      case 1:
      case 2:
        a.push(typename C::value_type(r.value()));
        break;
      case 3:
        a.emplace(r.value());
        break;
      case 4:
        if (!a.empty()) {
          a.pop();
        }
        break;
      case 5:
        a.swap(b);
        break;
      case 6:
        d.comparison(a, b);
        break;
      default:
        b = a;
        break;
      }
      if (a.size() >= capacity) {
        a.pop();
      }
      if (!a.empty()) {
        d.add(number(a.top()));
      }
      d.add(a.size());
    }
    return d.value;
  }
};

struct queue_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    C a{}, b{};
    for (unsigned step = 0; step < steps; ++step) {
      switch (r.below(8)) {
      case 0:
      case 1:
      case 2:
        a.push(typename C::value_type(r.value()));
        break;
      case 3:
        a.emplace(r.value());
        break;
      case 4:
        if (!a.empty()) {
          a.pop();
        }
        break;
      case 5:
        a.swap(b);
        break;
      case 6:
        d.comparison(a, b);
        break;
      default:
        b = a;
        break;
      }
      if (a.size() >= capacity) {
        a.pop();
      }
      if (!a.empty()) {
        d.add(number(a.front()) * 3 + number(a.back()));
      }
      d.add(a.size());
    }
    return d.value;
  }
};

struct priority_queue_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    C a{};
    for (unsigned step = 0; step < steps; ++step) {
      switch (r.below(6)) {
      case 0:
      case 1:
      case 2:
        a.push(typename C::value_type(r.value()));
        break;
      case 3:
        a.emplace(r.value());
        break;
      case 4:
        if (!a.empty()) {
          a.pop();
        }
        break;
      default: {
        C b(a);
        while (!b.empty()) {
          d.add(number(b.top()));
          b.pop();
        }
        break;
      }
      }
      if (a.size() >= capacity) {
        a.pop();
      }
      if (!a.empty()) {
        d.add(number(a.top()));
      }
      d.add(a.size());
    }
    return d.value;
  }
};

struct span_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    int memory[capacity]{};
    C a(memory);
    for (unsigned step = 0; step < steps; ++step) {
      const unsigned size = static_cast<unsigned>(a.size()),
                     i = r.below(size + 1);
      switch (r.below(8)) {
      case 0:
      case 1:
        if (i < size) {
          a[i] = r.value();
        }
        break;
      case 2:
        d.contents(a.first(i));
        break;
      case 3:
        d.contents(a.last(i));
        break;
      case 4:
        d.contents(a.subspan(i));
        break;
      case 5:
        d.contents(a.subspan(i, r.below(size - i + 1)));
        break;
      case 6:
        a = r.below(3) ? C(memory) : a.subspan(i / 2);
        break;
      default:
        if (size) {
          d.add(number(a.front()) * 3 + number(a.back()));
        }
        for (auto it = a.rbegin(); it != a.rend(); ++it) {
          d.add(number(*it));
        }
        d.add(a.size_bytes() + static_cast<u64>(a.empty()) +
              static_cast<u64>(a.end() - a.begin()));
        break;
      }
      d.contents(a);
    }
    return d.value;
  }
};

struct function_driver {
  template <class C> static constexpr u64 row(u64 seed) {
    random r(seed);
    digest d{};
    C a{}, b{};
    for (unsigned step = 0; step < steps; ++step) {
      const int x = r.value(), y = r.value(), z = r.value(), w = r.value();
      switch (r.below(9)) {
      case 0:
        a = C([](int i) { return i * 2; });
        break;
      case 1:
        a = [x](int i) { return i + x; };
        break;
      case 2:
        a = [x, y, z, w](int i) { return i * x + y * 100 + z * 10 + w; };
        break;
      case 3:
        b = a;
        break;
      case 4:
        a = std::move(b);
        b = nullptr;
        break;
      case 5:
        a.swap(b);
        break;
      case 6:
        d.add(static_cast<u64>(a == nullptr) +
              2 * static_cast<u64>(b != nullptr));
        break;
      case 7: {
        C c(a);
        if (c) {
          d.add(number(c(y)));
        }
        break;
      }
      default:
        if (r.below(4) == 0) {
          a = nullptr;
        }
        break;
      }
      d.add(static_cast<u64>(static_cast<bool>(a)));
      if (a) {
        d.add(number(a(x)));
      }
    }
    return d.value;
  }
};

struct digests {
  u64 row[5]{};
};
template <class Driver, class C, u64 First> constexpr digests run_five() {
  digests all{};
  for (u64 i = 0; i < 5; ++i) {
    all.row[i] = Driver::template row<C>(First + i);
  }
  return all;
}
template <class Driver, class C, u64 First>
inline constexpr digests while_compiling = run_five<Driver, C, First>();

template <class Driver, class Ctc, class Std, std::size_t... Group>
int compiled_rows(std::index_sequence<Group...>) {
  int right = 0;
  [[maybe_unused]] const auto check = [&](const digests &ours, u64 first) {
    for (u64 i = 0; i < 5; ++i) {
      right += ours.row[i] == Driver::template row<Std>(first + i);
    }
  };
  (check(while_compiling<Driver, Ctc, Group * 5>, Group * 5), ...);
  return right;
}

// Gives how many rows are the same before the first one that differs.
template <class Driver, class Ctc, class Std> u64 rows(u64 all) {
  for (u64 seed = 0; seed < all; ++seed) {
    if (Driver::template row<Ctc>(seed) != Driver::template row<Std>(seed)) {
      return seed;
    }
  }
  return all;
}

/// Compares rows of both, and says how many are the same if some aren't.
template <class Driver, class Ctc, class Std, std::size_t Compiled = 4>
bool holds(const char *what) {
  constexpr u64 all = 3000;
  const u64 right = rows<Driver, Ctc, Std>(all);
  const int compiled =
      compiled_rows<Driver, Ctc, Std>(std::make_index_sequence<Compiled>());
  if (right == all && compiled == static_cast<int>(Compiled * 5)) {
    return true;
  }
  std::printf("%s: %llu rows of %llu are the same, and %d of %d while "
              "compiling\n",
              what, right, all, compiled, static_cast<int>(Compiled * 5));
  return false;
}

/// The same for containers of numbers and of elements that own memory.
template <class Driver, template <class> class Ours,
          template <class> class Theirs>
bool holds_for_all(const char *what) {
  return holds<Driver, Ours<int>, Theirs<int>>(what) &&
         holds<Driver, Ours<heavy>, Theirs<heavy>, 0>(what);
}

} // namespace same

#endif
