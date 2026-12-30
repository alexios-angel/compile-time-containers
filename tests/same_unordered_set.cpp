// ctc::unordered_set and its relative do what those of std do.
#include <ctc/unordered_set.hpp>

#include <unordered_set>

#include "same.hpp"

template <class T> using set = ctc::unordered_set<T, same::capacity>;
template <class T> using std_set = std::unordered_set<T, same::hash_of>;
template <class T> using multiset = ctc::unordered_multiset<T, same::capacity>;
template <class T>
using std_multiset = std::unordered_multiset<T, same::hash_of>;

int main() {
  return same::holds_for_all<same::associative_driver<same::unordered_set_kind>,
                             set, std_set>("set") &&
                 same::holds_for_all<
                     same::associative_driver<same::unordered_multiset_kind>,
                     multiset, std_multiset>("multiset")
             ? 0
             : 1;
}
