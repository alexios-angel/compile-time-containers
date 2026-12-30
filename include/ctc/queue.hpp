#ifndef CTC_QUEUE_HPP
#define CTC_QUEUE_HPP

#include "adaptor.hpp"
#include "deque.hpp"
#include "function_of.hpp"
#include "vector.hpp"

namespace ctc {

namespace detail {
struct queue_kind;
struct priority_queue_kind;
} // namespace detail

/// std::queue with room for N elements inside itself.
CTC_EXPORT template <class T, size_t N, class Container = deque<T, N>>
struct queue : detail::adaptor<detail::queue_kind, queue<T, N, Container>, T,
                               Container> {
  using detail::adaptor<detail::queue_kind, queue<T, N, Container>, T,
                        Container>::adaptor;
  queue() = default;

  constexpr T &front() { return this->c.front(); }
  constexpr const T &front() const { return this->c.front(); }
  constexpr T &back() { return this->c.back(); }
  constexpr const T &back() const { return this->c.back(); }
  /// Takes away the element that has waited longest.
  constexpr void pop() { this->c.pop_front(); }
};

template <class Container>
queue(Container)
    -> queue<typename Container::value_type, Container::capacity(), Container>;

/// std::priority_queue with room for N elements inside itself. As in std, its
/// largest element is on top.
CTC_EXPORT template <class T, size_t N, class Compare = less,
                     class Container = vector<T, N>>
struct CTC_EMPTY_BASES priority_queue
    : detail::adaptor<detail::priority_queue_kind,
                      priority_queue<T, N, Compare, Container>, T, Container>,
      detail::function_of<Compare> {
  using base =
      detail::adaptor<detail::priority_queue_kind,
                      priority_queue<T, N, Compare, Container>, T, Container>;
  using value_compare = Compare;

  priority_queue() = default;
  constexpr explicit priority_queue(const Compare &compare)
      : detail::function_of<Compare>(compare) {}
  constexpr priority_queue(const Compare &compare, const Container &container)
      : base(container), detail::function_of<Compare>(compare) {
    order();
  }
  constexpr priority_queue(const Compare &compare, Container &&container)
      : base(static_cast<Container &&>(container)),
        detail::function_of<Compare>(compare) {
    order();
  }
  template <class It, class = detail::only_iterators<It>>
  constexpr priority_queue(It from, It upto, const Compare &compare = Compare())
      : base(from, upto), detail::function_of<Compare>(compare) {
    order();
  }
  template <class Tag, class Range,
            class = detail::when<detail::is_range_tag<Tag>>>
  constexpr priority_queue(Tag /*from_range*/, Range &&range,
                           const Compare &compare = Compare())
      : detail::function_of<Compare>(compare) {
    this->push_range(static_cast<Range &&>(range));
  }

  /// The largest element.
  constexpr const T &top() const { return this->c.front(); }
  // The base has these, too, but with its own emplace(). It can't call this
  // one: GCC 9 and 10 don't find the way while compiling, if the queue is a
  // part of something else.
  constexpr void push(const T &value) { emplace(value); }
  constexpr void push(T &&value) { emplace(static_cast<T &&>(value)); }
  template <class Range> constexpr void push_range(Range &&range) {
    for (auto &&element : range) {
      emplace(static_cast<decltype(element) &&>(element));
    }
  }
  template <class... Arguments>
  constexpr void emplace(Arguments &&...arguments) {
    this->c.emplace_back(static_cast<Arguments &&>(arguments)...);
    const size_t last = this->c.size() - 1;
    rise(0, last, static_cast<T &&>(this->c[last]));
  }
  constexpr void pop() {
    CTC_REQUIRE(!this->empty(), "ctc: the container is empty");
    const size_t last = this->c.size() - 1;
    if (last > 0) {
      sink(0, last, static_cast<T &&>(this->c[last]));
    }
    this->c.pop_back();
  }

private:
  /// Puts an element into a place that isn't used, and moves it up until its
  /// parent isn't smaller, but not above top.
  constexpr void rise(size_t top, size_t at, T one) {
    const auto &compare = this->get_();
    for (; at > top && compare(this->c[(at - 1) / 2], one); at = (at - 1) / 2) {
      this->c[at] = static_cast<T &&>(this->c[(at - 1) / 2]);
    }
    this->c[at] = static_cast<T &&>(one);
  }
  /// Puts an element where it belongs below top, a place that isn't used. All
  /// larger children move up first. It came from the end and nearly always
  /// belongs there, so that asking on the way down would be for nothing.
  constexpr void sink(size_t top, size_t size, T one) {
    const auto &compare = this->get_();
    size_t at = top;
    for (size_t child = (2 * at) + 1; child < size; child = (2 * at) + 1) {
      if (child + 1 < size) {
        child += CTC_UNFORESEEN(compare(this->c[child], this->c[child + 1]), 1);
      }
      this->c[at] = static_cast<T &&>(this->c[child]);
      at = child;
    }
    rise(top, at, static_cast<T &&>(one));
  }
  constexpr void order() {
    for (size_t at = this->c.size() / 2; at > 0; --at) {
      sink(at - 1, this->c.size(), static_cast<T &&>(this->c[at - 1]));
    }
  }
};

} // namespace ctc

#endif
