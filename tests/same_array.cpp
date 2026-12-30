// ctc::array does what std::array does.
#include <ctc/array.hpp>

#include <array>

#include "same.hpp"

template <class T> using ours = ctc::array<T, 6>;
template <class T> using theirs = std::array<T, 6>;

int main() {
  return same::holds_for_all<same::array_driver, ours, theirs>("array") ? 0 : 1;
}
