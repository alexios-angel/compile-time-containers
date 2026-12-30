// ctc::string does what std::string does.
#include <ctc/string.hpp>

#include <string>

#include "same.hpp"

using ours = ctc::string<same::capacity>;
// This one gets ctc's own views.
using longer = ctc::string<same::capacity + 1>;
template <> struct same::view_of<longer> {
  using type = ctc::string_view;
};

int main() {
  using same::holds, same::string_driver;
  const bool fine = holds<string_driver, ours, std::string>("string") &&
                    holds<string_driver, longer, std::string>("its views");
  return fine ? 0 : 1;
}
