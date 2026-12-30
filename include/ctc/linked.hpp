// Elements that know which one comes next: what list and forward_list are made
// of. They stay in their places, so that iterators and references to them stay
// valid.
#ifndef CTC_LINKED_HPP
#define CTC_LINKED_HPP

#include "chain.hpp"
#include "sequence.hpp"

namespace ctc::detail {

/// An iterator that goes from link to link.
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
    place = list->next_[place];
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

/// N elements and their links. The place 0 is behind the last element. If the
/// links go both ways, it is in front of the first one as well. A list whose
/// links go one way has another place there, because its before_begin() isn't
/// its end(). Places that became free are linked, too, and used again first.
template <class Kind, class Self, class T, size_t N, class Way>
struct linked : linked_base<Kind, Self, T, N, Way> {
  using number = number_upto<N>;
  using iterator = link_iterator<linked, T, Way>;
  using const_iterator = link_iterator<const linked, const T, Way>;
  static constexpr bool both_ways = !is_same<Way, one_way>;
  static constexpr size_t start_ = both_ways ? 0 : N + 1;

  size_t size_ = 0;
  size_t used_ = 0; // no place behind this one was ever used
  size_t free_ = 0; // the first one that is free again
  number next_[both_ways ? N + 1 : N + 2]{};
  number prev_[both_ways ? N + 1 : 1]{};
  places<T, N> places_ = places<T, N>::make();

  constexpr iterator begin() noexcept { return {this, next_[start_]}; }
  constexpr const_iterator begin() const noexcept {
    return {this, next_[start_]};
  }
  constexpr iterator end() noexcept { return {this, 0}; }
  constexpr const_iterator end() const noexcept { return {this, 0}; }
  constexpr size_t size() const noexcept { return size_; }
  [[nodiscard]] constexpr bool empty() const noexcept { return size_ == 0; }
  /// How many elements there is room for.
  static constexpr size_t capacity() noexcept { return N; }

  constexpr T &front() { return item_(next_[start_]); }
  constexpr const T &front() const { return item_(next_[start_]); }
  template <class... Arguments>
  constexpr T &emplace_front(Arguments &&...arguments) {
    return item_(
        link_(start_, next_[start_], static_cast<Arguments &&>(arguments)...));
  }
  /// Takes the first element away. There has to be one.
  constexpr void pop_front() { unlink_(start_, next_[start_]); }
  /// Takes all elements away.
  constexpr void clear() noexcept {
    // At run time, only elements that have to be destroyed are looked at.
    if (__builtin_is_constant_evaluated() || spare_of<T> == spare::nothing) {
      cut_to_(0);
    }
    for (; __builtin_is_constant_evaluated() && used_ > 0; --used_) {
      forget_(used_);
    }
    join_(start_, 0);
    size_ = 0;
    used_ = 0;
    free_ = 0;
  }
  /// Takes elements away at the end, or adds new ones, until there are so many.
  constexpr void resize(size_t count) {
    cut_to_(count);
    append_(count - size_);
  }
  constexpr void resize(size_t count, const T &value) {
    cut_to_(count);
    append_(count - size_, value);
  }

  constexpr size_t remove(const T &value) {
    const size_t size = size_;
    // The value may be in the list itself, and then it goes last.
    size_t kept = 0;
    size_t before_kept = 0;
    for (size_t before = start_, at = next_[start_]; at != 0;
         at = next_[before]) {
      if (!(item_(at) == value)) {
        before = at;
      } else if (__builtin_addressof(item_(at)) != __builtin_addressof(value)) {
        unlink_(before, at);
      } else {
        before_kept = before;
        kept = at;
        before = at;
      }
    }
    if (kept != 0) {
      unlink_(before_kept, kept);
    }
    return size - size_;
  }
  /// Takes away what a function says yes to, and gives how many those were.
  template <class Condition> constexpr size_t remove_if(Condition condition) {
    const size_t before = size_;
    erase_those_(condition);
    return before - size_;
  }
  /// Of equal elements that follow each other, only the first one stays.
  constexpr size_t unique() {
    return unique([](const T &a, const T &b) { return a == b; });
  }
  template <class Same> constexpr size_t unique(Same same) {
    const size_t before = size_;
    for (size_t at = next_[start_]; at != 0 && next_[at] != 0;) {
      if (same(item_(at), item_(next_[at]))) {
        unlink_(at, next_[at]);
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
    for (size_t at = start_; other.size_ > 0; other.pop_front()) {
      while (next_[at] != 0 && !compare(other.front(), item_(next_[at]))) {
        at = next_[at];
      }
      at = link_(at, next_[at], static_cast<T &&>(other.front()));
    }
  }
  /// Sorts the elements. Equal ones keep their order.
  constexpr void sort() { sort(less()); }
  template <class Compare> constexpr void sort(Compare compare) {
    size_t rest = next_[start_];
    const size_t first =
        sort_chain(next_, rest, size_, [&](size_t a, size_t b) {
          return compare(item_(a), item_(b));
        });
    next_[0] = 0;
    next_[start_] = static_cast<number>(first);
    if constexpr (both_ways) {
      size_t at = 0;
      do {
        prev_[next_[at]] = static_cast<number>(at);
        at = next_[at];
      } while (at != 0);
    }
  }
  constexpr void reverse() noexcept {
    size_t behind = 0;
    for (size_t at = next_[start_]; at != 0;) {
      const size_t next = next_[at];
      join_(at, behind);
      behind = at;
      at = next;
    }
    join_(start_, behind);
  }

  template <class Condition> constexpr void erase_those_(Condition &condition) {
    for (size_t before = start_, at = next_[start_]; at != 0;
         at = next_[before]) {
      if (condition(item_(at))) {
        unlink_(before, at);
      } else {
        before = at;
      }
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
    size_t last = start_;
    for (size_t at = other.next_[start_]; at != 0; at = other.next_[at]) {
      put(places_.items, at - 1, static_cast<Element>(other.item_(at)));
      ++size_;
      join_(last, at);
      join_(at, 0);
      last = at;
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
  /// The place in front of another one that comes later than the first.
  constexpr size_t in_front_of_(size_t place, size_t first) const {
    if constexpr (both_ways) {
      first = prev_[place];
    } else {
      while (next_[first] != place) {
        first = next_[first];
      }
    }
    return first;
  }
  constexpr size_t last_() const { return in_front_of_(0, start_); }
  constexpr void join_(size_t first, size_t second) {
    next_[first] = static_cast<number>(second);
    if constexpr (both_ways) {
      prev_[second] = static_cast<number>(first);
    }
  }
  constexpr void forget_(size_t place) {
    next_[place] = 0;
    if constexpr (both_ways) {
      prev_[place] = 0;
    }
  }
  /// Makes an element between two that follow each other, and gives its place.
  /// Whoever calls this knows both, and to look for one of them would take
  /// longer than all the rest.
  template <class... Arguments>
  constexpr size_t link_(size_t before, size_t next, Arguments &&...arguments) {
    CTC_REQUIRE(size_ < N, "ctc: the container is full");
    const size_t place = free_ == 0 ? used_ + 1 : free_;
    put(places_.items, place - 1, static_cast<Arguments &&>(arguments)...);
    if (free_ == 0) {
      used_ = place;
    } else {
      free_ = next_[place];
    }
    ++size_;
    join_(before, place);
    join_(place, next);
    return place;
  }
  /// Takes the element behind another one away.
  constexpr void unlink_(size_t before, size_t place) {
    CTC_REQUIRE(place != 0, "ctc: there is no element here");
    join_(before, next_[place]);
    vacate(places_.items, place - 1, place);
    --size_;
    if (__builtin_is_constant_evaluated() && place == used_) {
      forget_(place); // as if it had never been there
      --used_;
    } else {
      next_[place] = static_cast<number>(free_);
      free_ = place;
    }
  }
  /// Takes the elements behind the first ones away.
  constexpr void cut_to_(size_t count) {
    if (count >= size_) {
      return;
    }
    size_t last = start_;
    for (; count > 0; --count) {
      last = next_[last];
    }
    while (next_[last] != 0) {
      unlink_(last, next_[last]);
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
    forget_(used_);
    close_gap(next_, place);
    close_gap(prev_, place);
    --used_;
    --size_;
  }
  template <class... Arguments> constexpr void add_(Arguments &&...arguments) {
    link_(last_(), 0, static_cast<Arguments &&>(arguments)...);
  }
  template <class... Arguments>
  constexpr void append_(size_t count, const Arguments &...arguments) {
    for (size_t last = last_(); count > 0; --count) {
      last = link_(last, 0, arguments...);
    }
  }
  template <class It, class = only_iterators<It>>
  constexpr void append_(It from, It upto) {
    insert_(last_(), from, upto);
  }
  template <class Range> constexpr void append_range_(Range &&range) {
    insert_(last_(), static_cast<Range &&>(range));
  }
  /// Puts elements behind another one, and gives the last one of them.
  template <class It>
  constexpr size_t insert_(size_t behind, It from, It upto) {
    const size_t next = next_[behind];
    for (; from != upto; ++from) {
      behind = link_(behind, next, *from);
    }
    return behind;
  }
  template <class Range>
  constexpr size_t insert_(size_t behind, Range &&range) {
    const size_t next = next_[behind];
    for (auto &&element : range) {
      behind = link_(behind, next, static_cast<decltype(element) &&>(element));
    }
    return behind;
  }
  constexpr size_t insert_(size_t behind, size_t count, const T &value) {
    const size_t next = next_[behind];
    for (; count > 0; --count) {
      behind = link_(behind, next, value);
    }
    return behind;
  }
  /// Takes the elements from one place up to another one out of a list, which
  /// may be this one, and puts them between two that follow each other. The
  /// place in front of them is before.
  constexpr void splice_(size_t behind, size_t next, linked &other,
                         size_t before, size_t from, size_t upto) {
    if (from == upto || (&other == this && (next == from || next == upto))) {
      return;
    }
    if (&other == this) {
      const size_t last = in_front_of_(upto, from);
      join_(before, upto);
      join_(behind, from);
      join_(last, next);
      return;
    }
    while (from != upto) {
      const size_t following = other.next_[from];
      behind = link_(behind, next, static_cast<T &&>(other.item_(from)));
      other.unlink_(before, from);
      from = following;
    }
  }
};

} // namespace ctc::detail

#endif
