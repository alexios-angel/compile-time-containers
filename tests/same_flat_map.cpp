// ctc::flat_map and ctc::flat_multimap do what a map does.
#include <ctc/flat_map.hpp>

#include <map>

#include "same.hpp"

template <class T> using map = ctc::flat_map<T, T, same::capacity>;
template <class T> using std_map = std::map<T, T>;
template <class T> using multimap = ctc::flat_multimap<T, T, same::capacity>;
template <class T> using std_multimap = std::multimap<T, T>;

// While compiling, MSVC 14.29 doesn't find an assignment that a template needs
// in a switch, as the one in same.hpp does, if nobody needed it before. This
// function is no template.
constexpr bool moves() {
  multimap<int> from;
  from.insert({1, 2});
  multimap<int> to;
  to = static_cast<multimap<int> &&>(from);
  return from.empty() && to.size() == 1;
}
static_assert(moves());

#if defined(__clang__) && __clang_major__ < 18 && __cplusplus > 202002L
// Clang 17 can't compile the std::map of GCC 14 as C++23, so there is
// nothing to compare with.
int main() {}
#else
int main() {
  return same::holds_for_all<same::associative_driver<same::map_kind>, map,
                             std_map>("map") &&
                 same::holds_for_all<
                     same::associative_driver<same::multimap_kind>, multimap,
                     std_multimap>("multimap")
             ? 0
             : 1;
}
#endif
