#ifndef CTC_STACK_HPP
#define CTC_STACK_HPP

#include "adaptor.hpp"
#include "vector.hpp"

namespace ctc {

namespace detail {
struct stack_kind;
} // namespace detail

/// std::stack with room for N elements inside itself.
CTC_EXPORT template <class T, size_t N, class Container = vector<T, N>>
struct stack : detail::adaptor<detail::stack_kind, stack<T, N, Container>, T,
                               Container> {
  using detail::adaptor<detail::stack_kind, stack<T, N, Container>, T,
                        Container>::adaptor;
  stack() = default;

  /// The element that came last.
  constexpr T &top() { return this->c.back(); }
  constexpr const T &top() const { return this->c.back(); }
  /// Takes away the element that came last.
  constexpr void pop() { this->c.pop_back(); }
};

template <class Container>
stack(Container)
    -> stack<typename Container::value_type, Container::capacity(), Container>;

} // namespace ctc

#endif
