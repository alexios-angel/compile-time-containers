// ctc::set and ctc::multiset do what those of std do.
#include <ctc/set.hpp>

#include <set>

#include "same.hpp"

template <class T> using set = ctc::set<T, same::capacity>;
template <class T> using std_set = std::set<T>;
template <class T> using multiset = ctc::multiset<T, same::capacity>;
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
