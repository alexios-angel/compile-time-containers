// What stack, queue and priority_queue share: they hand on what another
// container does.
#ifndef CTC_ADAPTOR_HPP
#define CTC_ADAPTOR_HPP

#include "container.hpp"

namespace ctc::detail {

/// The container is public and has the name that it has in std, where it is
/// protected. Only so an adaptor can be a template argument.
template <class Kind, class Self, class T, class Container>
struct adaptor : comparable<Kind, Self> {
  using container_type = Container;
  using value_type = T;
  using size_type = size_t;
  using reference = T &;
  using const_reference = const T &;
  static constexpr bool moves_quietly = noexcept(Container(some<Container>()));

  Container c{};

  adaptor() = default;
  constexpr explicit adaptor(const Container &container) : c(container) {}
  constexpr explicit adaptor(Container &&container)
      : c(static_cast<Container &&>(container)) {}
  template <class It, class = only_iterators<It>>
  constexpr adaptor(It from, It upto) : c(from, upto) {}
  template <class Tag, class Range, class = when<is_range_tag<Tag>>>
  constexpr adaptor(Tag /*from_range*/, Range &&range) {
    push_range(static_cast<Range &&>(range));
  }

  [[nodiscard]] constexpr bool empty() const noexcept { return c.empty(); }
  /// Whether there is no room for another element.
  [[nodiscard]] constexpr bool full() const noexcept { return c.full(); }
  constexpr size_t size() const noexcept { return c.size(); }
  static constexpr size_t capacity() noexcept { return Container::capacity(); }

  /// Puts an element in. There has to be room for it.
  constexpr void push(const T &value) { self().emplace(value); }
  constexpr void push(T &&value) { self().emplace(static_cast<T &&>(value)); }
  template <class... Arguments>
  constexpr decltype(auto) emplace(Arguments &&...arguments) {
    return c.emplace_back(static_cast<Arguments &&>(arguments)...);
  }
  template <class Range> constexpr void push_range(Range &&range) {
    for (auto &&element : range) {
      self().emplace(static_cast<decltype(element) &&>(element));
    }
  }
  constexpr void swap(Self &other) noexcept(moves_quietly) {
    exchange(self(), other);
  }
  constexpr const Container &compared_() const noexcept { return c; }

private:
  constexpr Self &self() noexcept { return static_cast<Self &>(*this); }
};

} // namespace ctc::detail

#endif
