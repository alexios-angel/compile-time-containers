// ctc::unordered_map and its relative do what those of std do.
#include <ctc/unordered_map.hpp>

#include <unordered_map>

#include "same.hpp"

template <class T> using map = ctc::unordered_map<T, T, same::capacity>;
template <class T> using std_map = std::unordered_map<T, T, same::hash_of>;
template <class T>
using multimap = ctc::unordered_multimap<T, T, same::capacity>;
template <class T>
using std_multimap = std::unordered_multimap<T, T, same::hash_of>;
template <class T> using large_map = ctc::unordered_map<T, T, 40>;
template <class T>
using std_large_map = std::unordered_map<T, T, same::hash_of>;

#if defined(__clang__) && __clang_major__ < 18 && __cplusplus > 202002L
// Clang 17 can't compile the std::unordered_map of GCC 14 as C++23, so there is
// nothing to compare with.
int main() {}
#else
int main() {
  return same::holds_for_all<same::associative_driver<same::unordered_map_kind>,
                             map, std_map>("map") &&
                 same::holds_for_all<
                     same::associative_driver<same::unordered_multimap_kind>,
                     multimap, std_multimap>("multimap") &&
                 same::holds_for_all<
                     same::associative_driver<same::unordered_map_kind>,
                     large_map, std_large_map>("large_map")
             ? 0
             : 1;
}
#endif
