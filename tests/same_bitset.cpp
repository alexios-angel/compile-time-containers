// ctc::bitset does what std::bitset does.
#include <ctc/bitset.hpp>

#include <bitset>

#include "same.hpp"

template <std::size_t N> bool holds() {
  return same::holds<same::bitset_driver, ctc::bitset<N>, std::bitset<N>>(
      "bitset");
}

int main() { return holds<7>() && holds<64>() && holds<100>() ? 0 : 1; }
