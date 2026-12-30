// Elements that ask a lot of a container.
#ifndef CTC_TESTS_ELEMENTS_HPP
#define CTC_TESTS_ELEMENTS_HPP

#include <cstddef>
#include <initializer_list>
#include <type_traits>

/// Counts how many are alive. It has no default constructor, and a moved-from
/// one shows it.
struct counted {
  static inline int alive = 0;
  int value;

  explicit counted(int v) : value(v) { ++alive; }
  counted(const counted &other) : value(other.value) { ++alive; }
  counted(counted &&other) noexcept : value(other.value) {
    other.value = -1;
    ++alive;
  }
  counted &operator=(const counted &) = default;
  counted &operator=(counted &&other) noexcept {
    value = other.value;
    if (this != &other) {
      other.value = -1;
    }
    return *this;
  }
  ~counted() {
    value = -2;
    --alive;
  }
  friend bool operator==(const counted &a, const counted &b) {
    return a.value == b.value;
  }
  friend bool operator<(const counted &a, const counted &b) {
    return a.value < b.value;
  }
};

/// Owns memory and can only be moved.
struct only_moves {
  int *place;

  explicit only_moves(int v) : place(new int(v)) {}
  only_moves(only_moves &&other) noexcept : place(other.place) {
    other.place = nullptr;
  }
  only_moves &operator=(only_moves &&other) noexcept {
    int *const kept = place;
    place = other.place;
    other.place = kept;
    return *this;
  }
  ~only_moves() { delete place; }
  int value() const { return place != nullptr ? *place : -1; }
  friend bool operator==(const only_moves &a, const only_moves &b) {
    return a.value() == b.value();
  }
  friend bool operator<(const only_moves &a, const only_moves &b) {
    return a.value() < b.value();
  }
};

/// Stays where it was made.
struct pinned {
  const int value;

  explicit pinned(int v) : value(v) {}
  pinned(const pinned &) = delete;
  pinned &operator=(const pinned &) = delete;
};

/// An ordinary type: no default constructor and no comparisons.
struct id {
  int value;
  constexpr explicit id(int v) : value(v) {}
};

/// Has a default, but says that nobody gets it by accident: an array of these
/// can't start with {}.
struct strict {
  int value;
  constexpr explicit strict() : value(3) {}
  constexpr explicit strict(int v) : value(v) {}
};

/// Can be a template argument, and its default isn't zero.
struct corner {
  int x = 3, y = 4;
  friend constexpr bool operator==(const corner &a, const corner &b) {
    return a.x == b.x && a.y == b.y;
  }
  friend constexpr bool operator<(const corner &a, const corner &b) {
    return a.x != b.x ? a.x < b.x : a.y < b.y;
  }
};

/// Whether a container can be given a list of other elements.
template <class Container>
constexpr bool
takes_a_list(std::initializer_list<typename Container::value_type> list) {
  Container one{*list.begin()};
  return &(one = list) == &one && one == Container(list);
}

/// Whether id can be an element while compiling: it takes __builtin_bit_cast,
/// which GCC has since version 11.
#if defined(__clang__) || defined(_MSC_VER) || __GNUC__ >= 11
#define CTC_TEST_IDS_WHILE_COMPILING 1
#else
#define CTC_TEST_IDS_WHILE_COMPILING 0
#endif

#if __cplusplus >= 202002L || (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L)
/// Two values are the same template argument if these are the same type.
template <auto Value> struct tag {};
template <auto A, auto B>
inline constexpr bool same_argument = std::is_same_v<tag<A>, tag<B>>;
#endif

#endif
