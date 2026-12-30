// ctc: there is no element with this key
#include <ctc/map.hpp>
#include <ctc/string.hpp>

constexpr ctc::map<ctc::string<8>, int, 4> legs{{"cat", 4}, {"bird", 2}};
constexpr int fish = legs.at("fish");
