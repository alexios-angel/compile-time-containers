// How a container keeps elements inside itself: places for them, and what it
// takes to fill, move and empty those. It works alike while compiling and at
// run time, and for every type of element.
#ifndef CTC_STORAGE_HPP
#define CTC_STORAGE_HPP

#include "base.hpp"

namespace ctc::detail {

/// What is in a place that isn't used.
enum class spare : unsigned char {
  value, // T{}
  zero, // an element whose bytes are zero, as the compiler can't work out a T{}
  bytes, // no element, but it can be copied and forgotten as bytes are
  nothing,
};

/// Whether the compiler can work out a T{}, and an array can start with {} for
/// each element, which takes a constructor that isn't explicit. The second one
/// is only asked for its type: MSVC 14.29 can't work out a call with braces.
template <class T, class = void>
inline constexpr bool has_constant_default = false;
template <class T>
inline constexpr bool has_constant_default<
    T, when<accepts<T>(T{}), decltype(void(accepts<T>({})))>> = true;

template <class T> inline constexpr bool is_pair = false;
template <class A, class B> inline constexpr bool is_pair<pair<A, B>> = true;

/// Whether the compiler can work out a T{}. Both parts of a pair are asked for
/// themselves, because clang stops if a pair is asked that has a part without a
/// default value.
template <class T> constexpr bool has_default() {
  if constexpr (is_pair<T>) {
    return has_default<decltype(T::first)>() &&
           has_default<decltype(T::second)>();
  } else {
    return has_constant_default<T>;
  }
}

template <size_t Size> struct zeros {
  unsigned char all[Size]{};
};

#if defined(__clang__) || defined(_MSC_VER) || __GNUC__ >= 11
template <class T> constexpr T zeroed() {
  return __builtin_bit_cast(T, zeros<sizeof(T)>{});
}
template <class T, class = void>
inline constexpr bool has_constant_zero = false;
template <class T>
inline constexpr bool
    has_constant_zero<T, decltype(void(only_if<accepts<T>(zeroed<T>())>()))> =
        true;
#else
template <class T> T zeroed();
template <class T> inline constexpr bool has_constant_zero = false;
#endif

template <class T> constexpr spare choose_spare() {
  if constexpr (CTC_IS_TRIVIALLY_DESTRUCTIBLE(T) && __is_assignable(T &, T) &&
                has_default<T>()) {
    return spare::value;
  } else if constexpr (__is_trivially_copyable(T) && __is_constructible(T, T)) {
    return __is_assignable(T &, T) && has_constant_zero<T> ? spare::zero
                                                           : spare::bytes;
  } else {
    return spare::nothing;
  }
}
template <class T> inline constexpr spare spare_of = choose_spare<T>();

/// Whether there is always an element in a place, so that a new one is given to
/// it by an assignment.
template <class T>
inline constexpr bool always_filled =
    spare_of<T> == spare::value || spare_of<T> == spare::zero;

/// Before C++26, the compiler can't make an element in a given place. So while
/// it works out a container, all places have an element from the start, and a
/// new one is assigned to it, also if elements have to be destroyed. At run
/// time none is made too early. Large containers don't do so, because the
/// compiler would fill all global ones.
#if CTC_STANDARD > 201703L
template <class T, size_t M>
inline constexpr bool filled_while_compiling =
    M <= 5000 && __is_assignable(T &, T) && spare_of<T> == spare::nothing &&
    has_default<T>();
#else
template <class T, size_t M>
inline constexpr bool filled_while_compiling = false;
#endif

/// How many places there are for so many elements. An array has at least one.
template <size_t N> inline constexpr size_t places_for = N == 0 ? 1 : N;

/// Memory for elements. All members are public, because only then a container
/// can be a template argument.
template <class T, size_t N, spare = spare_of<T>> struct places {
  T items[places_for<N>]{};
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ == 10
  // GCC 10 tells a place that was never used from one that is empty again.
  static constexpr places make() noexcept {
    places made;
    for (T &one : made.items) {
      one = T{};
    }
    return made;
  }
#else
  static constexpr places make() noexcept { return places(); }
#endif
};

template <class T, size_t N> struct places<T, N, spare::zero> {
  T items[places_for<N>];
  static constexpr places make() noexcept { return zeroed<places>(); }
};

template <class T, size_t N> struct places<T, N, spare::bytes> {
  union {
    char none;
    T items[places_for<N>];
  };
  constexpr places() noexcept : none() {}
  static constexpr places make() noexcept { return places(); }
};

struct fill_all {};
template <class T, size_t N> struct places<T, N, spare::nothing> {
  union {
    char none;
    T items[places_for<N>];
  };
  static constexpr bool fills = filled_while_compiling<T, places_for<N>>;
  constexpr places() noexcept : none() {}
  constexpr explicit places(fill_all /*of them*/) : items{} {}
  places(const places &) = delete;
  places &operator=(const places &) = delete;
  CTC_CONSTEXPR_20 ~places() { end_all(); }
  constexpr void end_all() noexcept {
    if constexpr (fills) {
      for (size_t i = 0; __builtin_is_constant_evaluated() && i < N; ++i) {
        items[i].~T();
      }
    }
  }
  static constexpr places make() {
    if constexpr (fills) {
      if (__builtin_is_constant_evaluated()) {
        return places(fill_all());
      }
    }
    return places();
  }
};

template <class T, class First, class... Rest>
constexpr T make_parts(First &&first, Rest &&...rest);

/// An element, made from arguments. Parentheses don't fit an aggregate before
/// C++20, so that one is made with braces. The first part of a pair is made
/// from the first argument, and the second one from all others.
template <class T, class... Arguments>
constexpr T make(Arguments &&...arguments) {
  if constexpr (__is_constructible(T, Arguments...)) {
    return T(static_cast<Arguments &&>(arguments)...);
  } else if constexpr (is_pair<T>) {
    return make_parts<T>(static_cast<Arguments &&>(arguments)...);
  } else {
    return T{static_cast<Arguments &&>(arguments)...};
  }
}
template <class T, class First, class... Rest>
constexpr T make_parts(First &&first, Rest &&...rest) {
  return {
      make<decltype(T::first)>(static_cast<First &&>(first)),
      make<decltype(T::second)>(static_cast<Rest &&>(rest)...),
  };
}

// The functions below take the array of a container and numbers of places in
// it. They never take pointers, because GCC keeps something in memory for every
// pointer that it works out while compiling, and those are gigabytes in the
// end.

/// Whether the only argument can be given to an element that is there already.
template <class T, class... Arguments>
inline constexpr bool is_new_value = false;
template <class T, class Argument>
inline constexpr bool is_new_value<T, Argument> =
    is_same<bare<Argument>, T> && __is_assignable(T &, Argument);

/// Makes an element in a place that isn't used.
template <class T, size_t M, class... Arguments>
constexpr void put(T (&all)[M], size_t at, Arguments &&...arguments) {
  if constexpr (filled_while_compiling<T, M>) {
    if (__builtin_is_constant_evaluated()) {
      all[at] = make<T>(static_cast<Arguments &&>(arguments)...);
      return;
    }
  }
  if constexpr (!always_filled<T>) {
    ::new (CTC_AT(all + at))
        T(make<T>(static_cast<Arguments &&>(arguments)...));
  } else if constexpr (is_new_value<T, Arguments...>) {
    ((all[at] = static_cast<Arguments &&>(arguments)), ...);
  } else {
    all[at] = make<T>(static_cast<Arguments &&>(arguments)...);
  }
}

/// What is in a place that isn't used, if something always is.
template <class T> constexpr T unused() {
  if constexpr (spare_of<T> == spare::value) {
    return T{};
  } else {
    return zeroed<T>();
  }
}

/// Ends the life of elements. While compiling, their places are as new after
/// that, so that containers with the same elements are the same template
/// argument.
template <class T, size_t M>
constexpr void vacate(T (&all)[M], size_t from, size_t upto) {
  if constexpr (filled_while_compiling<T, M>) {
    for (; __builtin_is_constant_evaluated() && from < upto; ++from) {
      all[from] = T{};
    }
  }
  if constexpr (spare_of<T> == spare::nothing) {
    for (; from < upto; ++from) {
      all[from].~T();
    }
  } else if constexpr (always_filled<T>) {
    if (!__builtin_is_constant_evaluated()) {
      return;
    }
    for (; from < upto; ++from) {
      all[from] = unused<T>();
    }
  }
}

template <size_t...> struct numbers {};
using eight = numbers<0, 1, 2, 3, 4, 5, 6, 7>;
using sixteen = numbers<0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15>;

template <class T, size_t M, size_t... Index>
constexpr void copy_some(T (&all)[M], size_t to, const T *from,
                         numbers<Index...> /*how many*/) {
  ((all[to + Index] = from[Index]), ...);
}
template <class T, size_t M, size_t... Index>
constexpr void fill_some(T (&all)[M], size_t from, const T &value,
                         numbers<Index...> /*how many*/) {
  ((all[from + Index] = value), ...);
}
template <class T, size_t M, size_t... Index>
constexpr void slide_some_down(T (&all)[M], size_t to, size_t from,
                               numbers<Index...> /*how many*/) {
  ((all[to + Index] = all[from + Index]), ...);
}
template <class T, size_t M, size_t... Index>
constexpr void slide_some_up(T (&all)[M], size_t to, size_t from,
                             numbers<Index...> /*how many*/) {
  ((all[to - Index] = all[from - Index]), ...);
}

/// Copies elements into places that aren't used, from a pointer or from another
/// iterator that can jump.
template <class T, size_t M, class It>
constexpr void copy_to(T (&all)[M], size_t to, It from, size_t many) {
  constexpr bool is_near = is_same<It, T *> || is_same<It, const T *>;
  if (many == 0) {
    return; // from may be a null pointer then, and memmove() must not get one
  }
  if constexpr (is_near && __is_trivially_copyable(T)) {
    if (CTC_CAN_MOVE_MEMORY()) {
      CTC_MOVE_MEMORY(static_cast<void *>(all + to), from, many * sizeof(T));
      return;
    }
  }
  if constexpr (is_near && always_filled<T>) {
    for (; many >= 8; many -= 8, to += 8, from += 8) {
      copy_some(all, to, from, eight());
    }
    for (; many > 0; --many) {
      all[to++] = *from++;
    }
  } else {
    for (; many > 0; --many) {
      put(all, to++, *from++);
    }
  }
}

/// Makes copies of a value in places that aren't used.
template <class T, size_t M>
constexpr void fill(T (&all)[M], size_t from, size_t many, const T &value) {
  if constexpr (always_filled<T>) {
    for (; many >= 8; many -= 8, from += 8) {
      fill_some(all, from, value, eight());
    }
    for (; many > 0; --many) {
      all[from++] = value;
    }
  } else {
    for (; many > 0; --many) {
      put(all, from++, value);
    }
  }
}

/// Before version 16, GCC needs up to 300 bytes for each pair that it copies
/// while compiling and nearly none for its members, but these take twice as
/// many steps. So large containers save memory there, and small ones save
/// steps.
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ < 16
template <class T, size_t M>
inline constexpr bool by_members = is_pair<T> && M > 2000;
#else
template <class T, size_t M> inline constexpr bool by_members = false;
#endif

/// Moves one element to another place.
template <class T, size_t M>
constexpr void slide_one(T (&all)[M], size_t to, size_t from) {
  if constexpr (by_members<T, M>) {
    all[to].first = static_cast<decltype(T::first) &&>(all[from].first);
    all[to].second = static_cast<decltype(T::second) &&>(all[from].second);
  } else {
    all[to] = static_cast<T &&>(all[from]);
  }
}

// What the compiler has to do for one element is little against what a loop
// costs it, so that it moves many at once.
template <class T, size_t M>
inline constexpr bool many_at_once =
    __is_trivially_copyable(T) && !by_members<T, M>;
template <class T, size_t M>
constexpr void slide_down(T (&all)[M], size_t to, size_t from, size_t many) {
  if constexpr (many_at_once<T, M>) {
    for (; many >= 16; many -= 16, to += 16, from += 16) {
      slide_some_down(all, to, from, sixteen());
    }
  }
  for (; many > 0; --many) {
    slide_one(all, to++, from++);
  }
}
template <class T, size_t M>
constexpr void slide_up(T (&all)[M], size_t to, size_t from, size_t many) {
  if constexpr (many_at_once<T, M>) {
    for (; many >= 16; many -= 16) {
      slide_some_up(all, to + many - 1, from + many - 1, sixteen());
    }
  }
  for (; many > 0; --many) {
    slide_one(all, to + many - 1, from + many - 1);
  }
}

/// Moves elements to places where others are or spare ones, which may be some
/// of their own.
template <class T, size_t M>
constexpr void slide(T (&all)[M], size_t to, size_t from, size_t many) {
  if constexpr (__is_trivially_copyable(T)) {
    if (many == 0) {
      return; // often at the end, and a call for nothing takes time as well
    }
    if (CTC_CAN_MOVE_MEMORY()) {
      CTC_MOVE_MEMORY(static_cast<void *>(all + to), all + from,
                      many * sizeof(T));
      return;
    }
  }
  if (to < from) {
    slide_down(all, to, from, many);
  } else if (from < to) {
    slide_up(all, to, from, many);
  }
}

/// Elements of a container in the opposite order. They are asked for by their
/// number, so that it can be anyone.
template <class Row>
constexpr void reverse(Row &row, size_t from, size_t upto) {
  for (; from + 1 < upto; ++from) {
    exchange(row.element_(from), row.element_(--upto));
  }
}

/// Swaps two pieces that follow each other.
template <class Row>
constexpr void rotate(Row &row, size_t from, size_t middle, size_t upto) {
  reverse(row, from, middle);
  reverse(row, middle, upto);
  reverse(row, from, upto);
}

/// What a container needs whose elements can't be copied and destroyed all at
/// once: it does so one by one. Core has clear() and take_(), which gets the
/// elements of another one.
template <class Core> struct owner : Core {
  using Core::Core;
  owner() = default;
  constexpr owner(const owner &other) : owner() { this->take_(other); }
  constexpr owner(owner &&other) noexcept(Core::moves_quietly) : owner() {
    this->take_(static_cast<owner &&>(other));
  }
  constexpr owner &operator=(const owner &other) {
    if (this != &other) {
      this->clear();
      this->take_(other);
    }
    return *this;
  }
  constexpr owner &operator=(owner &&other) noexcept(Core::moves_quietly) {
    if (this != &other) {
      this->clear();
      this->take_(static_cast<owner &&>(other));
    }
    return *this;
  }
  CTC_CONSTEXPR_20 ~owner() { this->clear(); }
};
/// Only elements that need it get one, as every base class makes the compiler
/// take one more step for each element.
template <class Core, class T>
using owned = choose<spare_of<T> != spare::nothing, Core, owner<Core>>;

} // namespace ctc::detail

#endif
