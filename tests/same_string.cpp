// ctc::string does what std::string does.
#include <ctc/string.hpp>

#include <string>

#include "same.hpp"

int main() {
  using ours = ctc::string<same::capacity>;
  return same::holds<same::string_driver, ours, std::string>("string") ? 0 : 1;
}
