// ctc::list does what std::list does.
#include <ctc/list.hpp>

#include <list>

#include "same.hpp"

template <class T> using ours = ctc::list<T, same::capacity>;
template <class T> using theirs = std::list<T>;

int main() {
  return same::holds_for_all<same::list_driver, ours, theirs>("list") ? 0 : 1;
}
