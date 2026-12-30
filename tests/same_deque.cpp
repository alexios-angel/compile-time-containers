// ctc::deque does what std::deque does.
#include <ctc/deque.hpp>

#include <deque>

#include "same.hpp"

template <class T> using ours = ctc::deque<T, same::capacity>;
template <class T> using theirs = std::deque<T>;

int main() {
  return same::holds_for_all<same::deque_driver, ours, theirs>("deque") ? 0 : 1;
}
