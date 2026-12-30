// ctc::forward_list does what std::forward_list does.
#include <ctc/forward_list.hpp>

#include <forward_list>

#include "same.hpp"

template <class T> using ours = ctc::forward_list<T, same::capacity>;
template <class T> using theirs = std::forward_list<T>;

int main() {
  return same::holds_for_all<same::forward_list_driver, ours, theirs>(
             "forward_list")
             ? 0
             : 1;
}
