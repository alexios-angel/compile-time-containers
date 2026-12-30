// ctc: this text doesn't begin with a number
#include <ctc/string.hpp>

constexpr int answer = ctc::stoi(ctc::string<8>("forty"));
