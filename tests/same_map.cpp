// ctc::map and ctc::multimap do what those of std do.
#include <ctc/map.hpp>

#include <map>

#include "same.hpp"

template <class T> using map = ctc::map<T, T, same::capacity>;
template <class T> using std_map = std::map<T, T>;
template <class T> using multimap = ctc::multimap<T, T, same::capacity>;
template <class T> using std_multimap = std::multimap<T, T>;

int main() {
  return same::holds_for_all<same::associative_driver<same::map_kind>, map,
                             std_map>("map") &&
                 same::holds_for_all<
                     same::associative_driver<same::multimap_kind>, multimap,
                     std_multimap>("multimap")
             ? 0
             : 1;
}
