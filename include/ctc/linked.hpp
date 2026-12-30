// Elements that know which one comes next: what list and forward_list are made
// of. They stay in their places, so that iterators and references to them stay
// valid.
#ifndef CTC_LINKED_HPP
#define CTC_LINKED_HPP

#include "chain.hpp"
#include "sequence.hpp"

namespace ctc::detail {

/// An iterator that goes from link to link. The place 0 is in front of the
/// first element and behind the last one. Only a forward_list has to tell these
/// two apart, and so its before_begin() has a place that no element can have.
template <class List, class T, class Category>
struct link_iterator : steps<link_iterator<List, T, Category>, Category> {
  using value_type = typename without_const<T>::type;
  using difference_type = ptrdiff_t;
  using reference = T &;
  using pointer = T *;

  List *list = nullptr;
  size_t place = 0;

  constexpr link_iterator() = default;
  constexpr link_iterator(List *of, size_t at) : list(of), place(at) {}
  template <class Other, class = when<is_same<const Other, List>>>
  constexpr link_iterator(
      const link_iterator<Other, value_type, Category> &other)
      : list(other.list), place(other.place) {}

  constexpr T &operator*() const { return list->item_(place); }
  constexpr T *operator->() const { return __builtin_addressof(**this); }
  constexpr link_iterator &operator++() {
    place = list->next_[!is_same<Category, one_way> || place <= List::capacity()
                            ? place
                            : 0];
    return *this;
  }
  template <class C = Category, class = when<is_same<C, two_ways>>>
  constexpr link_iterator &operator--() {
    place = list->prev_[place];
    return *this;
  }
  friend constexpr bool operator==(const link_iterator &a,
                                   const link_iterator &b) {
    return a.place == b.place;
  }
  /// The unordered containers had these two when they were made otherwise. They
  /// walk.
  template <class C = Category, class = when<is_same<C, counted_way>>>
  constexpr T &operator[](size_t steps) const {
    link_iterator it = *this;
    for (; steps > 0; --steps) {
      ++it;
    }
    return *it;
  }
  template <class C = Category, class = when<is_same<C, counted_way>>>
  constexpr ptrdiff_t operator-(link_iterator from) const {
    ptrdiff_t steps = 0;
    for (; !(from == *this); ++from) {
      ++steps;
    }
    return steps;
  }
};

template <class Kind, class Self, class T, size_t N, class Way> struct linked;
template <class Kind, class Self, class T, size_t N, class Way,
          class It = link_iterator<linked<Kind, Self, T, N, Way>, T, Way>,
          class ConstIt =
              link_iterator<const linked<Kind, Self, T, N, Way>, const T, Way>>
using linked_base = with_front<
    choose<is_same<Way, two_ways>, sequence<Kind, Self, T, It, ConstIt>,
           assignable<container<Kind, Self, T, It, ConstIt>, Self, T>>,
    T>;

/// N elements and their links. Places that became free are linked as well, and
/// used again first.
template <class Kind, class Self, class T, size_t N, class Way>
struct linked : linked_base<Kind, Self, T, N, Way> {
  using number = number_upto<N>;
  using iterator = link_iterator<linked, T, Way>;
  using const_iterator = link_iterator<const linked, const T, Way>;

  size_t size_ = 0;
  size_t used_ = 0; // no place behind this one was ever used
  size_t free_ = 0; // the first one that is free again
  number next_[N + 1]{};
  number prev_[N + 1]{};
  places<T, N> places_ = places<T, N>::make();

  constexpr iterator begin() noexcept { return {this, next_[0]}; }
  constexpr const_iterator begin() const noexcept { return {this, next_[0]}; }
  constexpr iterator end() noexcept { return {this, 0}; }
  constexpr const_iterator end() const noexcept { return {this, 0}; }
  constexpr size_t size() const noexcept { return size_; }
  [[nodiscard]] constexpr bool empty() const noexcept { return size_ == 0; }
  static constexpr size_t capacity() noexcept { return N; }

  constexpr T &front() { return item_(next_[0]); }
  constexpr const T &front() const { return item_(next_[0]); }
  template <class... Arguments>
  constexpr T &emplace_front(Arguments &&...arguments) {
    return item_(link_(next_[0], static_cast<Arguments &&>(arguments)...));
  }
  constexpr void pop_front() { unlink_(next_[0]); }
  constexpr void clear() noexcept {
    while (size_ > 0) {
      unlink_(prev_[0]);
    }
    for (; __builtin_is_constant_evaluated() && used_ > 0; --used_) {
      next_[used_] = 0;
    }
    used_ = 0;
    free_ = 0;
  }
  constexpr void resize(size_t count) {
    while (size_ > count) {
      unlink_(prev_[0]);
    }
    append_(count - size_);
  }
  constexpr void resize(size_t count, const T &value) {
    while (size_ > count) {
      unlink_(prev_[0]);
    }
    append_(count - size_, value);
  }

  constexpr size_t remove(const T &value) {
    const size_t before = size_;
    size_t kept =
        0; // the value may be in the list itself, and then it goes last
    for (size_t at = next_[0]; at != 0;) {
      const size_t next = next_[at];
      if (__builtin_addressof(item_(at)) == __builtin_addressof(value)) {
        kept = item_(at) == value ? at : 0;
      } else if (item_(at) == value) {
        unlink_(at);
      }
      at = next;
    }
    if (kept != 0) {
      unlink_(kept);
    }
    return before - size_;
  }
  template <class Condition> constexpr size_t remove_if(Condition condition) {
    const size_t before = size_;
    erase_those_(condition);
    return before - size_;
  }
  constexpr size_t unique() {
    return unique([](const T &a, const T &b) { return a == b; });
  }
  template <class Same> constexpr size_t unique(Same same) {
    const size_t before = size_;
    for (size_t at = next_[0]; at != 0 && next_[at] != 0;) {
      if (same(item_(at), item_(next_[at]))) {
        unlink_(next_[at]);
      } else {
        at = next_[at];
      }
    }
    return before - size_;
  }
  constexpr void merge(linked &other) { merge(other, less()); }
  constexpr void merge(linked &&other) { merge(other, less()); }
  template <class Compare>
  constexpr void merge(linked &&other, Compare compare) {
    merge(other, compare);
  }
  /// Takes the elements of another sorted list, so that this one stays sorted.
  /// Elements live inside their list, so they move from one to the other here,
  /// and iterators don't follow them.
  template <class Compare>
  constexpr void merge(linked &other, Compare compare) {
    if (&other == this) {
      return;
    }
    for (size_t at = next_[0]; other.size_ > 0; other.pop_front()) {
      while (at != 0 && !compare(other.front(), item_(at))) {
        at = next_[at];
      }
      link_(at, static_cast<T &&>(other.front()));
    }
  }
  constexpr void sort() { sort(less()); }
  template <class Compare> constexpr void sort(Compare compare) {
    size_t rest = next_[0], at = 0;
    next_[0] = static_cast<number>(
        sort_chain(next_, rest, size_, [&](size_t a, size_t b) {
          return compare(item_(a), item_(b));
        }));
    do {
      prev_[next_[at]] = static_cast<number>(at);
      at = next_[at];
    } while (at != 0);
  }
  constexpr void reverse() noexcept {
    size_t at = 0;
    do {
      const number next = next_[at];
      next_[at] = prev_[at];
      prev_[at] = next;
      at = next;
    } while (at != 0);
  }

  template <class Condition> constexpr void erase_those_(Condition &condition) {
    for (size_t at = next_[0]; at != 0;) {
      const size_t next = next_[at];
      if (condition(item_(at))) {
        unlink_(at);
      }
      at = next;
    }
  }
  constexpr void take_(const linked &other) { take_all_<const T &>(other); }
  constexpr void take_(linked &&other) {
    take_all_<T &&>(other);
    other.clear();
  }
  /// Every element gets the place that it had in the other list, because
  /// buckets know them by their places.
  template <class Element, class Other> constexpr void take_all_(Other &other) {
    used_ = other.used_;
    for (size_t at = other.next_[0]; at != 0; at = other.next_[at]) {
      put(places_.items, at - 1, static_cast<Element>(other.item_(at)));
      ++size_;
      join_(prev_[0], at);
      join_(at, 0);
    }
    free_ = other.free_;
    for (size_t at = free_; at != 0; at = next_[at]) {
      next_[at] = other.next_[at];
    }
  }

  constexpr T &item_(size_t place) {
    CTC_REQUIRE(place != 0, "ctc: there is no element here");
    return places_.items[place - 1];
  }
  constexpr const T &item_(size_t place) const {
    CTC_REQUIRE(place != 0, "ctc: there is no element here");
    return places_.items[place - 1];
  }
  constexpr void join_(size_t first, size_t second) {
    next_[first] = static_cast<number>(second);
    prev_[second] = static_cast<number>(first);
  }
  /// Makes an element in front of another one.
  template <class... Arguments>
  constexpr size_t link_(size_t next, Arguments &&...arguments) {
    CTC_REQUIRE(size_ < N, "ctc: the container is full");
    const size_t place = free_ == 0 ? used_ + 1 : free_;
    put(places_.items, place - 1, static_cast<Arguments &&>(arguments)...);
    if (free_ == 0) {
      used_ = place;
    } else {
      free_ = next_[place];
    }
    ++size_;
    join_(prev_[next], place);
    join_(place, next);
    return place;
  }
  constexpr void unlink_(size_t place) {
    CTC_REQUIRE(place != 0, "ctc: there is no element here");
    join_(prev_[place], next_[place]);
    vacate(places_.items, place - 1, place);
    --size_;
    prev_[place] = 0;
    if (place == used_) {
      next_[place] = 0;
      --used_;
    } else {
      next_[place] = static_cast<number>(free_);
      free_ = place;
    }
  }
  /// Takes an element away, and the ones in the places behind it move up. No
  /// place may be free before.
  constexpr void close_(size_t place) {
    join_(prev_[place], next_[place]);
    slide(places_.items, place - 1, place, used_ - place);
    slide(next_, place, place + 1, used_ - place);
    slide(prev_, place, place + 1, used_ - place);
    vacate(places_.items, used_ - 1, used_);
    next_[used_] = 0;
    prev_[used_] = 0;
    close_gap(next_, place);
    close_gap(prev_, place);
    --used_;
    --size_;
  }
  template <class... Arguments> constexpr void add_(Arguments &&...arguments) {
    link_(0, static_cast<Arguments &&>(arguments)...);
  }
  template <class... Arguments>
  constexpr void append_(size_t count, const Arguments &...arguments) {
    for (; count > 0; --count) {
      link_(0, arguments...);
    }
  }
  template <class It, class = only_iterators<It>>
  constexpr void append_(It from, It upto) {
    insert_(0, from, upto);
  }
  /// Puts elements in front of another one, and gives the place of the first of
  /// them.
  template <class It> constexpr size_t insert_(size_t next, It from, It upto) {
    const size_t before = prev_[next];
    for (; from != upto; ++from) {
      link_(next, *from);
    }
    return next_[before];
  }
  template <class Range>
  constexpr size_t insert_range_(size_t next, Range &&range) {
    const size_t before = prev_[next];
    for (auto &&element : range) {
      link_(next, static_cast<decltype(element) &&>(element));
    }
    return next_[before];
  }
  constexpr size_t insert_(size_t next, size_t count, const T &value) {
    const size_t before = prev_[next];
    for (; count > 0; --count) {
      link_(next, value);
    }
    return next_[before];
  }
  /// Takes the elements from one place up to another one out of a list, which
  /// may be this one, and puts them in front of the element at next.
  constexpr void splice_(size_t next, linked &other, size_t from, size_t upto) {
    if (from == upto || (&other == this && (next == from || next == upto))) {
      return;
    }
    if (&other == this) {
      const size_t last = prev_[upto];
      join_(prev_[from], upto);
      join_(prev_[next], from);
      join_(last, next);
      return;
    }
    while (from != upto) {
      const size_t following = other.next_[from];
      link_(next, static_cast<T &&>(other.item_(from)));
      other.unlink_(from);
      from = following;
    }
  }
};

} // namespace ctc::detail

#endif
