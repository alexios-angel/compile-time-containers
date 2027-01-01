<h1 align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset=".github/banner.png">
    <img src=".github/banner.gif" width="100%" alt="ctc: containers for C++. The compiler fills them, and your program starts with them full. A crane named compiler loads a ship named constexpr with vector, map, string and more. Then it sets a flag, main(), and leaves the harbor.">
  </picture>
</h1>

**`vector`, `map`, `string` and the rest of the family. The compiler fills them, and your program starts with them full.**

[![CI](https://github.com/alexios-angel/compile-time-containers/actions/workflows/ci.yml/badge.svg)](https://github.com/alexios-angel/compile-time-containers/actions/workflows/ci.yml)
[![C++17 and later](https://img.shields.io/badge/C%2B%2B-17%20and%20later-blue)](#compilers)
[![Header only](https://img.shields.io/badge/header-only-blue)](#start-in-a-minute)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

```c++
#include "ctc.hpp"
#include <iostream>

// The compiler runs this. Your program never does.
constexpr auto primes = [] {
  ctc::vector<int, 10> found; // with room for 10 numbers
  for (int n = 2; !found.full(); ++n) {
    bool is_prime = true;
    for (int p : found) {
      is_prime = is_prime && n % p != 0;
    }
    if (is_prime) {
      found.push_back(n);
    }
  }
  return found;
}();

static_assert(primes.back() == 29); // it is all known before anything runs

int main() {
  for (int p : primes) {
    std::cout << p << " ";
  }
}
```

```text
2 3 5 7 11 13 17 19 23 29
```

The ten numbers are in the finished program as if you had typed them by hand.

`std::vector` can't do this. Since C++20 it works while compiling, but it has to give all of its memory back before the
compiler is done, so nothing of it is left when your program starts. A container of ctc keeps its elements inside
itself. It has nothing to give back, and so it may stay.

## Why you may like it

- **There is nothing new to learn.** `push_back`, `insert`, `find`, `erase`, iterators: everything has the name and
  the meaning that it has in `std`. Even what C++23 and C++26 have added is there, also when your compiler is set to
  C++17. The only new thing is a number that says how many elements there is room for.
- **Your mistakes don't compile.** One element too many, an index that doesn't exist, a key that nobody has put in:
  while compiling, each of them is an error that says what is wrong. [See what that looks like](#when-something-is-wrong).
- **It is light.** This is what an `#include` costs the compiler, in millions of instructions (GCC 13, C++20):

  ```text
  <ctc/vector.hpp> ████ 75
  <vector>         ███████████████████████████████████ 627
  <ctc/string.hpp> ██████ 103
  <string>         ████████████████████████████████████████████████ 863
  <ctc/map.hpp>    ██████ 99
  <map>            ███████████████████████████████ 565
  <ctc.hpp>        █████████████ 226, and that is all of it
  ```

- **It is fast when it runs, too.** Everything lies side by side, and nothing is ever allocated. Over 175 operations
  with 8, 64 and 1,000 elements, ctc needs on average 53 % of the time of `std` with GCC 16, and 52 % with clang 23.
  [Some are slower](#what-it-costs).
- **It never asks for memory.** That makes it good for firmware, drivers, games and audio, where `new` isn't welcome.
  (Only a [`cfunction`](#keep-a-function) with a large function in it does.)
- **A whole container can be a template argument.** `my_parser<ctc::vector<int, 3>{1, 2, 3}>` is fine in C++20.

**Contents:** [Start](#start-in-a-minute) | [Which one?](#which-one-do-i-need) | [Examples](#learn-it-by-example) |
[Trouble](#when-something-is-wrong) | [Promises](#what-you-can-rely-on) | [Differences from std](#differences-from-std) |
[Cost](#what-it-costs) | [Install](#install) | [For experts](#for-experts) | [From version 0.2](#moving-from-version-02) |
[Contributing](#contributing)

## Start in a minute

1. Put `ctc.hpp` beside your code. That is the whole library.

   ```sh
   curl -LO https://github.com/alexios-angel/compile-time-containers/raw/main/single-header/ctc.hpp
   ```

2. Save this as `hello.cpp`:

```c++
#include "ctc.hpp"
#include <iostream>

int main() {
  // The type goes first, then how many there is room for.
  ctc::vector<int, 8> numbers{3, 1, 2};
  numbers.push_back(4);

  // constexpr says: compiler, please do it now.
  static constexpr ctc::map<ctc::string<8>, int, 4> legs{{"cat", 4}, {"bird", 2}, {"snake", 0}};
  static_assert(legs.at("bird") == 2);

  std::cout << "A cat has " << legs.at("cat") << " legs, and " << numbers.size() << " numbers are here\n";
}
```

```text
A cat has 4 legs, and 4 numbers are here
```

3. Build and run it:

   ```sh
   c++ -std=c++20 hello.cpp -o hello && ./hello    # GCC, clang, Xcode
   cl /std:c++20 /EHsc hello.cpp && hello          # Visual Studio
   ```

C++17 is enough for nearly everything. [What needs C++20](#c17-and-c20) is a short list. You use CMake?
See [Install](#install).

## Which one do I need?

| You want | Take |
|---|---|
| a list of things, or you don't know yet | `ctc::vector<T, N>` |
| a list that can say that it is full | `ctc::inplace_vector<T, N>`, as in C++26 |
| exactly N things, always | `ctc::array<T, N>` |
| N times yes or no | `ctc::bitset<N>` |
| text | `ctc::string<N>`, and `ctc::string_view` to look at a part of one |
| to look at things that lie somewhere else | `ctc::span<T>`, as in C++20 |
| to look something up by its name or number | `ctc::map<Key, Value, N>` |
| to know whether something is there | `ctc::set<Key, N>` |
| the same, for code that is written for the flat containers of C++23 | `ctc::flat_set<Key, N>`, `ctc::flat_multiset<Key, N>` |
| a map whose keys and values each lie in a row of their own | `ctc::flat_map<Key, Value, N>`, `ctc::flat_multimap<Key, Value, N>` |
| the same with very many lookups, or in the order in which things came | `ctc::unordered_map<Key, Value, N>`, `ctc::unordered_set<Key, N>` |
| several values for one key | `ctc::multimap`, `ctc::multiset`, `ctc::unordered_multimap`, `ctc::unordered_multiset` |
| to add and take away at both ends | `ctc::deque<T, N>` |
| to put things in the middle while others stay where they are | `ctc::list<T, N>`, `ctc::forward_list<T, N>` |
| last in, first out | `ctc::stack<T, N>` |
| first in, first out | `ctc::queue<T, N>` |
| always the largest one first | `ctc::priority_queue<T, N>` |
| two things in one | `ctc::pair<A, B>` |
| to keep a function for later | `ctc::cfunction<int(int)>` |

`N` is the most elements that there will ever be. It costs memory, so don't ask for a million to be on the safe side.
[Too much can be taken away later](#take-only-the-room-that-you-need).

## Learn it by example

### Look things up

A table that is sorted and checked before your program starts. Nothing is parsed or allocated at run time, and a
lookup takes any text, without making a `ctc::string` of it first.

```c++
#include "ctc.hpp"
#include <iostream>
#include <string_view>

enum class op { add, sub, mul };

constexpr ctc::map<ctc::string<4>, op, 3> operations{
    {"add", op::add}, {"sub", op::sub}, {"mul", op::mul}};

int main() {
  for (std::string_view word : {"mul", "div"}) {
    auto found = operations.find(word);
    std::cout << word << (found != operations.end() ? " is fine\n" : " is unknown\n");
  }
}
```

```text
mul is fine
div is unknown
```

### Take over what is sorted already

```c++
constexpr int sorted[] = {1, 3, 5, 9};
constexpr ctc::flat_set<int, 8> odd(ctc::sorted_unique, sorted, sorted + 4);
std::cout << odd.contains(5) << odd.contains(6) << "\n"; // 10
```

A `ctc::set` is flat as well. This one has the functions of C++23's `std::flat_set`, such as `extract()` and `replace()`.

### Keep keys and values apart

A search in a `flat_map` only touches keys, and you can have all keys or all values as a vector:

```c++
constexpr ctc::flat_map<int, char, 4> letters{{3, 'c'}, {1, 'a'}, {2, 'b'}};
for (char letter : letters.values()) {
  std::cout << letter;
}
std::cout << letters.keys().back() << "\n"; // abc3
```

### Build a text

```c++
#include "ctc.hpp"
#include <iostream>

template <int Major, int Minor> constexpr auto version() {
  ctc::string<32> text = "version ";
  text += ctc::to_string(Major);
  text += '.';
  text += ctc::to_string(Minor);
  return text;
}

constexpr auto text = version<4, 2>();
static_assert(text == "version 4.2" && text.find("4.") == 8 && text.ends_with(".2"));

int main() { std::cout << text << " has " << text.size() << " letters\n"; }
```

```text
version 4.2 has 11 letters
```

A `ctc::string` turns into a `ctc::string_view` or a `std::string_view` by itself, so every function that takes one of
those takes it, too.

### Ask whether there is room

A `ctc::vector` that is full ends the program if it gets one more. An `inplace_vector` can do without:

```c++
ctc::inplace_vector<int, 2> seats{1, 2};
if (!seats.try_push_back(3)) {
  std::cout << "there is no seat for " << 3 << "\n"; // there is no seat for 3
}
```

### Take only the room that you need

Often you only know at the end how many there are. Work with plenty of room, and let `ctc::shrunk` cut it to size:

```c++
constexpr auto build = [] {
  ctc::vector<int, 1000> squares;
  for (int i = 1; i * i < 300; ++i) {
    squares.push_back(i * i);
  }
  return squares;
};
constexpr auto squares = ctc::shrunk<build()>(); // a ctc::vector<int, 17>
std::cout << squares.size() << " of " << squares.capacity() << "\n"; // 17 of 17
```

### Take any of them, without a template

```c++
#include "ctc.hpp"
#include <iostream>

constexpr int sum(ctc::span<const int> numbers) {
  int all = 0;
  for (int n : numbers) {
    all += n;
  }
  return all;
}

int main() {
  constexpr ctc::array<int, 5> five{1, 2, 3, 4, 5};
  ctc::span all(five);
  std::cout << sum(five) << " " << sum(all.first(2)) << " " << sum(all.last(2)) << " " << sum(all.subspan(1, 3)) << "\n"; // 15 3 9 9
}
```

### Give a container to a template

```c++
#include "ctc.hpp"
#include <iostream>

template <auto Words> constexpr bool is_one_of(ctc::string_view word) {
  return Words.contains(word);
}

int main() {
  constexpr ctc::set<ctc::string<5>, 3> keywords{"if", "else", "while"};
  std::cout << is_one_of<keywords>("else") << is_one_of<keywords>("elsa") << "\n"; // 10
}
```

Two containers with the same elements are the same argument, whatever was done to them before.
([Lists are special](#what-you-can-rely-on).)

### Keep your own types in it

Any type will do. It needs no default constructor, and a type that owns something is copied, moved and destroyed just
as in `std`:

```c++
#include "ctc.hpp"
#include <iostream>
#include <memory>

struct pet {
  explicit pet(const char *its_name) : name(its_name) {}
  const char *name;
};

int main() {
  ctc::vector<std::unique_ptr<pet>, 4> pets;
  pets.push_back(std::make_unique<pet>("Tom"));
  pets.push_back(std::make_unique<pet>("Rex"));
  pets.erase(pets.begin()); // Tom is gone, and his memory as well
  std::cout << pets.front()->name << "\n"; // Rex
}
```

### Keep a function

`std::function` doesn't work while compiling. `ctc::cfunction` does, since C++20:

```c++
constexpr int twenty = [] {
  ctc::vector<ctc::cfunction<int(int)>, 3> steps;
  steps.push_back([](int x) { return x + 1; });
  steps.push_back([factor = 4](int x) { return x * factor; });
  int x = 4;
  for (const auto &step : steps) {
    x = step(x);
  }
  return x;
}();
std::cout << twenty << "\n"; // 20
```

At run time it needs no memory as long as the function is no larger than three pointers. While compiling it does, and
has to give it back before the compiler is done. So a `cfunction` can help to make a `constexpr` variable, but it can't
be one.

### Cross out numbers

```c++
constexpr auto primes = [] {
  auto numbers = ctc::bitset<31>().set().reset(0).reset(1);
  for (size_t n = 2; n * n < numbers.size(); ++n) {
    for (size_t many = n * n; many < numbers.size(); many += n) {
      numbers.reset(many);
    }
  }
  return numbers;
}();
static_assert(primes.test(29) && !primes.test(27));
auto others = primes;
others.flip();
std::cout << primes.count() << " are prime, " << others.count() << " are not\n"; // 10 are prime, 21 are not
```

### Loop, sort and search

Every algorithm of `std` takes the iterators of ctc, and ranges and structured bindings work as well:

```c++
#include "ctc.hpp"
#include <algorithm>
#include <iostream>

int main() {
  ctc::vector<int, 8> v{5, 3, 9, 1};
  std::sort(v.begin(), v.end());
  erase_if(v, [](int x) { return x > 5; });
  for (int x : v) {
    std::cout << x << " ";
  }

  ctc::unordered_map<ctc::string<8>, int, 4> count;
  for (const char *word : {"to", "be", "or", "not", "to", "be"}) {
    ++count[word];
  }
  for (auto [word, times] : count) { // in the order in which they came
    std::cout << word << ":" << times << " ";
  }
}
```

```text
1 3 5 to:2 be:2 or:1 not:1
```

## When something is wrong

While compiling, a broken promise is an error. This function wants to put three elements where there is room for two:

```cpp
constexpr auto v = [] {
  ctc::vector<int, 2> v;
  v.push_back(1);
  v.push_back(2);
  v.push_back(3);
  return v;
}();
```

clang says this, among other things. GCC and MSVC have other words for the same:

```text
hello.cpp:3:16: error: constexpr variable 'v' must be initialized by a constant expression
...
ctc.hpp: note: in call to 'demand(false, &"ctc: the container is full"[0])'
...
hello.cpp:7:3: note: in call to 'v.push_back(3)'
    7 |   v.push_back(3);
      |   ^~~~~~~~~~~~~~
```

The line that you look for is the one with `ctc:` in it, and the lines around it say where the call came from. At run
time, the same mistake ends the program at once, instead of overwriting something else.

| The compiler says | What you can do |
|---|---|
| `ctc: the container is full` | make `N` larger |
| `ctc: there is no element with this index` | compare the index with `size()` first |
| `ctc: there is no element with this key` | `at()` needs a key that is there. Ask with `find()` or `contains()` |
| `ctc: the container is empty` | don't take from an empty one |
| `ctc: more letters than the capacity` | give the string more room |
| something about steps, operations or loop iterations | your function does much. Raise the limit: `-fconstexpr-steps=` (clang), `-fconstexpr-ops-limit=` and `-fconstexpr-loop-limit=` (GCC), `/constexpr:steps` (MSVC) |
| a type isn't structural | what you give to a template may only have public members, and so may its elements |
| `failure was caused by cast of object of dynamic type` (MSVC) | your container lies in another one. [Take another function, or a copy](#containers-in-containers-with-msvc) |

## What you can rely on

- **Memory.** All elements are inside the container, so it is as large as `N` elements and a few numbers. A large one
  should be `constexpr` or `static`, and not a local variable.
- **Capacity.** It never changes. `full()` says whether there is room, `capacity()` how much there is, and `reserve()`
  does nothing but check.
- **Exceptions.** ctc throws none, and works with `-fno-exceptions` and `-fno-rtti`.
- **Copies** of a container are as good as copies of its elements. It is trivially copyable if they are.
- **Threads.** As in `std`: any number of them may read, or one may write.
- **The same elements are the same template argument**, for every container but these: a `list` or `forward_list`
  depends on what was done to it, and a `deque` that gave away elements at its front, too, until `ctc::shrunk` makes a
  new one of it.

| | Look up | Add or take away | Iterators and references stay valid |
|---|---|---|---|
| `vector`, `string` | constant, by index | constant at the end, linear elsewhere | in front of the change |
| `deque` | constant, by index | constant at both ends, linear elsewhere | references: when only the ends change; iterators: until something is put in |
| `list`, `forward_list` | linear | constant | until their element is taken away |
| `set`, `map`, `multiset`, `multimap` | logarithmic | linear: what is behind moves | in front of the change |
| `unordered_...` | constant on average | constant on average | until their element is taken away |
| `priority_queue` | constant, the largest | logarithmic | |

The unordered containers keep the order in which their elements came. That is a promise, too.

## Differences from std

Nearly all members, types and functions that these containers have in `std` are there, from C++17 to C++26, whatever
standard you use. The rest is left out for a reason:

| Not there | Why |
|---|---|
| `allocator_type`, `get_allocator`, and constructors with an allocator | there is nothing to allocate |
| `traits_type` | letters are always compared as `std::char_traits` does it |
| `stof`, `stod`, `stold` | reading them right takes a lot of code. Use `std::strtod` |
| `std::hash` for strings | `<string_view>`, which has it, costs more than all of ctc in C++20. `ctc::hash` takes strings |
| `std::tuple_size`, `std::tuple_element` | `<utility>`, which has them, costs about twice as much as a `ctc::vector` in C++20. Structured bindings work without them |
| `target`, `target_type` | they need RTTI |
| `enable_view`, `enable_borrowed_range` | `<ranges>`, which has them, costs more than five times as much as all of ctc |

And this is there, but not quite the same:

- **What `std` answers with an exception ends the program**, or the compilation: `at()` with a wrong index or key,
  `stoi()` with a text that isn't a number, a container that is full.
- **Iterators don't move from one list to the other.** `splice` and `merge` between two lists move the elements, as
  each list keeps its own inside itself. Within one list, `splice` is what you know.
- **`swap` and moving** touch every element. A container of numbers that you moved from still has them.
- **`map{{1, 'a'}, {1, 'b'}}` keeps the last value** for a key. The first version of ctc promised that. `insert` keeps
  the first one, as in `std`.
- **The key of a map can be changed** through an iterator, because `ctc::pair<Key, Value>` has no `const` in it. Don't.
- **`string{3, 'x'}` is `"xxx"`.** That is another promise of the first version.
- **`string NAME("text")` without a size needs C++20**, and version 19 of clang, because `string` is another name for
  `basic_string<char, N>`. `basic_string NAME("text")` has no such limit.
- **`>>` and `getline` stop when a string is full**, and what is left stays in the stream.
- **`string + text` has room for both**, so its type is a longer string.
- **While compiling, some elements move that otherwise stay where they are:** those behind an element that an unordered
  container gives away, and those of a `deque` when `push_front` puts one in front of them. Don't keep iterators or
  references to them then.
- **Pointers have no hash**, because the compiler doesn't know where things will be. An unordered container with
  pointers as keys looks at one after the other.
- **A pointer to a member isn't a function** for `cfunction`. Use a lambda.
- **`sorted_unique` and `sorted_equivalent` are looked at, not believed.** If it isn't true, the container sorts.
- **`flat_map{{1, 'a'}, {1, 'b'}}` keeps the first value**, as in `std`. Only `map` and `unordered_map` keep the last.
- **`try_push_back` and `try_emplace_back` give a pointer**, where C++26 has a `std::optional<T &>`. `if (auto added =
  v.try_push_back(x))` and `*added` work with both. `try_append_range` was in earlier drafts and is still here.
  `unchecked_push_back` looks whether there is room, too.
- **`span` takes pointers and ranges with `data()`**, but no other iterators. It is never `explicit`, and an array of
  `std` gives one whose type doesn't know the size.
- **`to_array` needs elements that have a default value.**
- **`forward_list` knows its `size()`.**

### C++17 and C++20

| | C++17 | C++20 |
|---|---|---|
| Containers of numbers, letters, enums, pairs and simple structs | while compiling and at run time | the same |
| Containers of types with a destructor | at run time | while compiling, too, if there is a default value and room for up to 5,000 |
| Containers of types that can't be copied or assigned | at run time | at run time |
| `cfunction` | at run time | while compiling, too |
| A container as a template argument | as `const auto &`, for a `static constexpr` one | by value |
| `<=>` | | if you include `<compare>` |

## What it costs

**To include.** Millions of instructions that the compiler needs, C++20, without anything else in the file:

| | GCC 13 | GCC 16 | clang 23 |
|---|---|---|---|
| `array` | 45 (`std`: 279) | 59 (`std`: 368) | 72 (`std`: 346) |
| `vector` | 75 (`std`: 627) | 89 (`std`: 777) | 102 (`std`: 819) |
| `inplace_vector` | 76 | 90 | 103 |
| `string` | 103 (`std`: 863) | 118 (`std`: 1133) | 130 (`std`: 944) |
| `string_view` | 69 (`std`: 428) | 84 (`std`: 612) | 96 (`std`: 520) |
| `deque` | 75 (`std`: 548) | 90 (`std`: 705) | 103 (`std`: 637) |
| `list` | 76 (`std`: 478) | 91 (`std`: 675) | 99 (`std`: 577) |
| `forward_list` | 76 (`std`: 494) | 91 (`std`: 663) | 100 (`std`: 593) |
| `set` | 99 (`std`: 555) | 114 (`std`: 734) | 123 (`std`: 653) |
| `map` | 99 (`std`: 565) | 114 (`std`: 744) | 123 (`std`: 662) |
| `flat_set` | 101 | 116 | 125 |
| `flat_map` | 109 | 125 | 132 |
| `unordered_set` | 123 (`std`: 665) | 138 (`std`: 825) | 143 (`std`: 748) |
| `unordered_map` | 123 (`std`: 674) | 139 (`std`: 834) | 143 (`std`: 758) |
| `stack` | 77 (`std`: 553) | 92 (`std`: 719) | 105 (`std`: 645) |
| `queue` | 83 (`std`: 698) | 97 (`std`: 875) | 110 (`std`: 891) |
| `bitset` | 113 (`std`: 894) | 129 (`std`: 1175) | 138 (`std`: 969) |
| `span` | 45 (`std`: 352) | 59 (`std`: 537) | 72 (`std`: 469) |
| `cfunction` | 41 (`std`: 996) | 55 (`std`: 1080) | 68 (`std`: 1063) |
| all of `<ctc.hpp>` | 226 | 243 | 232 |

In C++17 each of them costs 106 to 150 million more, because ctc needs `<numeric>` there, for the tags of
iterators. All of `<ctc.hpp>` is 332 with GCC 13, 391 with GCC 16 and 346 with clang 23.

**To use while compiling.** 1,000 `push_back`, 500 insertions into a `map` and 10,000 letters for a `string` take
103 thousand steps with clang 23 and 3.0 million with GCC 16, all three together. The compilers stop at 1 million
(clang) and 33 million (GCC) if nobody tells them otherwise. A map with 5,000 keys in any order takes GCC 13 less than
30 seconds.

**When it runs.** Nanoseconds for one element of a container with 64 of them, compiled with `-O2`, on an AMD EPYC 9R14.
`std` had an easy time: its vectors and strings had reserved their memory, and its other containers got theirs from a
list of free blocks.

| | GCC 16 | `std` | clang 23 | `std` |
|---|---|---|---|---|
| vector, push_back | 0.3 | 0.7 | 0.1 | 0.6 |
| vector, insert and erase in the middle | 13.7 | 14.1 | 13.5 | 13.5 |
| deque, first in, first out | 1.0 | 1.4 | 0.8 | 1.1 |
| list, push_back | 1.4 | 3.6 | 1.4 | 3.6 |
| string, push_back | 0.5 | 0.9 | 0.5 | 0.9 |
| map, copy | 0.1 | 4.0 | 0.1 | 3.4 |
| cfunction, call | 1.7 | 1.4 | 1.6 | 1.7 |
| cfunction, make a large one | 3.1 | 12.7 | 3.2 | 13.0 |
| set, find, random | 6.0 | 20.8 | 5.9 | 12.0 |
| map, find, random | 6.0 | 22.3 | 5.9 | 12.2 |
| map, fill, random | 22.3 | 42.2 | 23.3 | 48.2 |
| map of texts, find, random | 48.8 | 47.6 | 54.6 | 60.6 |
| unordered_map, find, random | 0.7 | 1.9 | 0.8 | 1.6 |
| unordered_map, erase and insert again, random | 5.1 | 21.7 | 8.3 | 21.3 |
| unordered_map of texts, find, random | 9.7 | 15.7 | 9.5 | 14.4 |
| list, sort, random | 25.0 | 39.3 | 26.3 | 40.0 |
| priority_queue, push all, pop all, random | 25.4 | 21.6 | 23.7 | 30.3 |

"Random" means that each search asks for another key, and that other numbers are sorted each time. A processor learns an
order that repeats, and then such figures look better than they are.

With GCC 16, a search in a `set` of 1,000 numbers takes 9.6 ns, and in one of `std` 38.6. In an
`unordered_set` with 8 to 1,000 numbers it takes 0.7 ns if they are 1, 3, 5 and so on, where `std` takes 1.9.
For 1,000 numbers from anywhere it is 3.1 ns, and 7.8 in `std`.

Of all 524 measurements with GCC 16, 92 are more than 10 % slower than in `std`, and 48 of 435 with clang 23. These
are the ones that you may notice, with GCC 16 if nothing else is said:

- **Walking through a `list`, a `forward_list` or an unordered container** takes 1.0 ns for each element instead of
  0.8, because a number has to be turned into an address. A `deque` takes 0.5 instead of 0.3.
- **Taking something out of a large `set` or `map` and putting it in again:** 136.0 ns instead of 104.8 at 1,000
  elements, because all that is behind it moves. With texts as keys it is 669.8 instead of 235.8, and 198.4 instead of
  132.5 for each one of 1,000 texts that are put in one by one. Do you do that a lot? Take an unordered one.
- **Finding a number in a small `map` or `set`, if the order repeats:** 6.2 ns instead of 2.8, and the same as in `std`
  with clang. A search without branches has nothing that the processor could learn.
- **`[]`** checks its index, also at run time. At random places that is 0.4 ns instead of 0.3.
- **A `priority_queue`:** 25.4 ns instead of 21.6 to put a number in and to take it out. With clang it is faster:
  23.7 instead of 30.3.
- **Putting something in the middle of a `string` and taking it out again:** 20.7 ns instead of 10.4. Assigning a word to
  one takes 12.2 instead of 10.0. With clang both are as fast as in `std`.
- **Comparing two `unordered_map` with texts as keys:** 6.4 ns for each element instead of 4.4.

## Install

ctc is a folder of headers, and has no dependencies.

- **One file:** [single-header/ctc.hpp](single-header/ctc.hpp).
- **Copy** the folder `include/`, and include `<ctc.hpp>` or only what you need, such as `<ctc/vector.hpp>`.
- **CMake**, 3.14 or newer:

  ```cmake
  include(FetchContent)
  FetchContent_Declare(ctc GIT_REPOSITORY https://github.com/alexios-angel/compile-time-containers GIT_TAG v0.3.1)
  FetchContent_MakeAvailable(ctc)
  target_link_libraries(your_program PRIVATE ctc::ctc)
  ```

  After `cmake --install`, `find_package(ctc)` and `pkg-config ctc` find it as well.
- **A module:** with `-DCTC_MODULE=ON`, C++20 and CMake 3.28, `import ctc;` works.

### Compilers

| | Versions | Standards |
|---|---|---|
| GCC | 9 and newer | C++17 to C++26 |
| clang | 14 and newer, with libstdc++ and libc++ | C++17 to C++26 |
| MSVC | 14.29 (Visual Studio 2019 16.11) and newer | C++17 and later |
| AppleClang | Xcode 16 and newer | C++17 and later |

CI builds and tests all of these, so its badge at the top says whether they work today.

GCC 9 knows only parts of C++20. With `-std=c++2a`, it gets from ctc what C++17 has.

#### Containers in containers with MSVC

While compiling, MSVC refuses some functions of a container that lies in another one or in an array. Take another
function, or change a copy and put it back:

```c++
constexpr auto rows = [] {
  ctc::vector<ctc::vector<int, 4>, 3> all{{1}, {2}};
  all[1].emplace_back(3); // MSVC refuses all[1].push_back(3)
  auto copy = all[1];
  copy.insert(copy.begin(), 0);
  all[1] = copy;
  return all;
}();
std::cout << rows[1].size() << "\n"; // 3
```

| It takes | It refuses |
|---|---|
| `emplace_back`, `emplace_front`, `push`, `pop_back`, `resize`, `clear`, `=` with another container | `push_back`, `push_front`, `assign`, `= {...}`, `swap`, `insert` and `erase` of one element |
| `[]` with a number, `front`, `back`, `data`, `size`, `empty`, `find`, loops | `[]` and `at` with a key, `contains`, `count`, `full`, `rbegin`, `cbegin` |
| `+=`, `append`, `insert`, `assign`, `==` and `<` of strings | `==` and `<` of other containers |

At run time everything works. So does a container that is a member of what lies there, such as the value of a `map`.

MSVC 14.29 also says `call of undefined function` if the first to move a `flat_map` while compiling is a `switch` in a
template. An `if` works.

#### Many searches in a constant with GCC 9

GCC 9 copies a whole constant each time it reads one of its elements. For 800 searches in a `constexpr` `map` of 800, it
takes 2.2 GB of memory, and 1.7 GB if you write the search yourself over a `std::array`. Let the function that searches
take the container by value, not by reference, and it is 0.1 GB. Newer versions need no such care.

## For experts

### How it works

A container is a stack of small base classes, and each of them adds what follows from the ones below:

```text
comparable     == != < > <= >= <=>, from the elements
  container      types, empty(), full(), cbegin(), swap(), ...
    reversible     rbegin(), rend(), ...
      assignable     assign(), assign_range()
        sequence       push_back(), insert(), erase(), append_range(), ...
          row            elements side by side: vector, string, deque
          linked         elements with numbers of their neighbours: list, forward_list, unordered_...
            keyed          everything with keys, over a sorted row or over buckets
```

- **Elements are in a plain array** as long as that makes no difference: `T items[N]{}`, for every `T` that has a
  constant default value and nothing to do in its destructor. This is what lets a container be a template argument.
  For other types the array is in a union, and only as many elements are alive as `size()` says.
- **Places that aren't used are `T{}` while compiling**, so that two containers with the same elements are the same
  template argument. At run time nobody cleans up.
- **Links are numbers.** A pointer into itself would be wrong after each copy. They have four bytes, although one would
  often do, because processors are slow to read such a small piece that was just written. Sorting a list changes nothing
  but these numbers. A map that is filled from a range sorts such numbers first, and then swaps each element into its
  place.
- **A `deque` is a ring.** While compiling, its elements begin at the first place as long as nobody takes one from the
  front.
- **All that comes from outside is in [base.hpp](include/ctc/base.hpp):** `std::initializer_list`, `std::byte`, a few
  tags in C++17, and builtins that GCC, clang and MSVC share. Define `CTC_STD_HEADER` as the name of another header,
  such as [this small one](tests/without-std/std.hpp), and ctc takes them from there and works without a standard
  library.

### Add a container

It takes one header, and one line in [ctc.hpp](include/ctc.hpp). This one keeps the last `N` things that it was given:

```c++
#include "ctc.hpp"
#include <iostream>

struct history_kind; // only histories can be compared with histories

template <class T, size_t N>
struct history : ctc::detail::constructors<ctc::detail::row<
                     history_kind, history<T, N>, T, N, ctc::detail::shape::ring>> {
  constexpr void pop_front() { this->cut_front_(1); }
  constexpr void remember(const T &value) {
    if (this->full()) {
      pop_front();
    }
    this->push_back(value);
  }
};

constexpr auto last_three = [] {
  history<int, 3> all;
  for (int i = 1; i <= 10; ++i) {
    all.remember(i);
  }
  return all;
}();
static_assert(last_three.front() == 8 && last_three[1] == 9 && *last_three.rbegin() == 10);

int main() {
  for (int one : last_three) {
    std::cout << one << " ";
  }
}
```

```text
8 9 10
```

Iterators, comparisons, `insert`, `erase`, `assign` and all the rest came with the row. Members whose names end with an
underscore belong to ctc itself. They are public only because a template argument may not have private members.

## Moving from version 0.2

The [tests of the first version](tests/cxx20) and two libraries that were written for it compile unchanged as C++20.
Your program may need a change:

- **Includes.** `ctc.hpp` doesn't bring in `<string_view>`, `<type_traits>`, `<utility>` and `<cstdlib>` any more.
  Include what you use.
- **`data()`** is gone from `deque` and the unordered containers, because their elements don't begin at the first place,
  or aren't in order. Use their iterators, which are classes now, as those of the lists are.
- **`<`** is gone from the unordered containers, as in `std`. `==` is there.
- **The hash** that you give to an unordered container is used now. Keys that are equal need equal hashes.
- **CMake.** Ask for `find_package(ctc 0.3)`. A request for 0.2 isn't met by this version. The Makefile is gone.

And two mistakes are mended:

- `ctc::string{'a', 'b'}` is `"ab"`.
- `v.insert(v.begin(), v.front())` inserts the first element. It inserted something else before.

## Contributing

`./check` does what CI does: it checks the format, builds all tests with warnings as errors, and runs them with
sanitizers, and it runs all code in this file. A test says what has to be true in a `CHECK(...)`, which is looked at
twice: while compiling and again when the test runs. For every container, thousands of random operations are compared
with what `std` does. [AGENTS.md](AGENTS.md) has the rules for AI assistants, and they do no harm to humans either.

## License

[MIT](LICENSE)
