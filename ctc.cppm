// ctc as a C++ module: `import ctc;`
module;

#include <cstddef>
#include <cstdlib>
#include <initializer_list>
#include <iosfwd>
#include <string_view>
#include <type_traits>
#include <utility>

export module ctc;

#define CTC_IN_A_MODULE
#include "include/ctc.hpp"
