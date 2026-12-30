// ctc::flat_set and ctc::flat_multiset do what a set does.
#include <ctc/flat_set.hpp>

#include <set>

#include "same.hpp"

template <class T> using set = ctc::flat_set<T, same::capacity>;
template <class T> using std_set = std::set<T>;
template <class T> using multiset = ctc::flat_multiset<T, same::capacity>;
template <class T> using std_multiset = std::multiset<T>;

int main() {
  return same::holds_for_all<same::associative_driver<same::set_kind>, set,
                             std_set>("set") &&
                 same::holds_for_all<
                     same::associative_driver<same::multiset_kind>, multiset,
                     std_multiset>("multiset")
             ? 0
             : 1;
}
