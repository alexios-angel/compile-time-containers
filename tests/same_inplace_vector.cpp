// ctc::inplace_vector does what a vector does.
#include <ctc/inplace_vector.hpp>

#include <vector>

#include "same.hpp"

template <class T>
using inplace_vector = ctc::inplace_vector<T, same::capacity>;
template <class T> using std_inplace_vector = std::vector<T>;

int main() {
  return same::holds_for_all<same::vector_driver, inplace_vector,
                             std_inplace_vector>("inplace_vector")
             ? 0
             : 1;
}
