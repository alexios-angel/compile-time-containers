// How a container keeps an order, a hash or an equality.
#ifndef CTC_FUNCTION_OF_HPP
#define CTC_FUNCTION_OF_HPP

#include "base.hpp"

namespace ctc::detail {

/// Keeps a function object, or makes a new one each time if it has nothing to
/// keep.
template <class Function, int Which = 0,
          bool Keeps = !(__is_empty(Function) && __is_constructible(Function))>
struct function_of {
  function_of() = default;
  constexpr function_of(const Function & /*all of them are alike*/) {}
  static constexpr Function get_() { return Function(); }
};
template <class Function, int Which> struct function_of<Function, Which, true> {
  Function function_;
  constexpr function_of() : function_() {}
  constexpr function_of(const Function &function) : function_(function) {}
  constexpr const Function &get_() const { return function_; }
};

} // namespace ctc::detail

#endif
