// ctc::vector does what std::vector does.
#include <ctc/vector.hpp>

#include <vector>

#include "same.hpp"

template <class T> using ours = ctc::vector<T, same::capacity>;
template <class T> using theirs = std::vector<T>;

int main() {
  return same::holds_for_all<same::vector_driver, ours, theirs>("vector") ? 0
                                                                          : 1;
}
