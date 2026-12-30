// Chains of numbers: next[i] says which one follows i, and 0 ends a chain.
// Elements are sorted by such a chain, because a number is moved faster than an
// element.
#ifndef CTC_CHAIN_HPP
#define CTC_CHAIN_HPP

#include "storage.hpp"

namespace ctc::detail {

/// A type that has the numbers from 0 to N. One or two bytes would often be
/// enough, but processors are slow to read what was just written in such small
/// pieces: to put an element into a list and to take it out again took more
/// than twice as long.
template <size_t N>
using number_upto = choose<(N < 0xFFFFFFFF), unsigned int, size_t>;

/// Makes one sorted chain of two, and gives its first number. Of two equal ones
/// that of a comes first. next[0] isn't used by any chain, so that it can be
/// where this one begins.
template <class Number, size_t M, class Less>
constexpr size_t merge_chains(Number (&next)[M], size_t a, size_t b,
                              const Less &less) {
  size_t last = 0;
  while (a != 0 && b != 0) {
    if (less(b, a)) {
      next[last] = static_cast<Number>(b);
      last = b;
      b = next[b];
    } else {
      next[last] = static_cast<Number>(a);
      last = a;
      a = next[a];
    }
  }
  next[last] = static_cast<Number>(a + b); // one of them is 0
  return next[0];
}

/// Sorts the next numbers of a chain, and gives the first one. What follows
/// them is in rest afterwards.
template <class Number, size_t M, class Less>
constexpr size_t sort_chain(Number (&next)[M], size_t &rest, size_t count,
                            const Less &less) {
  if (count < 2) {
    const size_t only = count == 0 ? 0 : rest;
    rest = next[only];
    next[only] = 0;
    return only;
  }
  const size_t a = sort_chain(next, rest, count / 2, less);
  const size_t b = sort_chain(next, rest, count - (count / 2), less);
  return merge_chains(next, a, b, less);
}

/// Corrects chains after a number that they don't have any more was taken out
/// of the row of all numbers.
template <class Number, size_t M>
constexpr void close_gap(Number (&next)[M], size_t gone) {
  for (Number &number : next) {
    if (number > gone) {
      number = static_cast<Number>(number - 1);
    }
  }
}

/// Moves an element to a place in front of it.
template <class Row>
constexpr void move_element(Row &row, size_t to, size_t from) {
  row.element_(to) =
      static_cast<typename Row::value_type &&>(row.element_(from));
}

/// Puts the elements of a row in the order of a chain. The number of the first
/// element is 1.
template <class Row, class Number, size_t M>
constexpr void arrange(Row &row, Number (&next)[M], size_t first) {
  for (size_t at = 1; first != 0; ++at) {
    while (first < at) {
      first = next[first];
    } // it had to make room, and this is where it went
    const size_t following = next[first];
    if (first != at) {
      exchange(row.element_(at - 1), row.element_(first - 1));
      next[first] = next[at];
      next[at] = static_cast<Number>(first);
    }
    first = following;
  }
}

} // namespace ctc::detail

#endif
