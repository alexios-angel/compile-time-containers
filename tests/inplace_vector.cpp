#include <ctc/inplace_vector.hpp>

#include "check.hpp"
#include "elements.hpp"

using V = ctc::inplace_vector<int, 4>;

CHECK(V{1, 2} == V{1, 2} && V{1, 2} < V{1, 3} && V(3, 7) == V{7, 7, 7});
CHECK(V::capacity() == 4 && V::max_size() == 4);

constexpr bool says_when_it_is_full() {
  V v{1, 2};
  v.push_back(3) = 4;
  int *const made = v.try_push_back(5);
  const int value = 6;
  return made != nullptr && *made == 5 && v.full() &&
         v.try_push_back(6) == nullptr && v.try_push_back(value) == nullptr &&
         v.try_emplace_back(6) == nullptr && v == V{1, 2, 4, 5};
}
CHECK(says_when_it_is_full());

constexpr bool takes_what_fits() {
  const int more[] = {1, 2, 3, 4, 5};
  V v{9};
  const int *const rest = v.try_append_range(more);
  V other{7, 7, 7};
  const V source{8, 9};
  return rest == more + 3 && v == V{9, 1, 2, 3} &&
         other.try_append_range(source) == source.begin() + 1 &&
         other == V{7, 7, 7, 8};
}
CHECK(takes_what_fits());

constexpr bool does_what_a_vector_does() {
  const int value = 2;
  V v;
  v.unchecked_push_back(1);
  v.unchecked_push_back(value);
  v.unchecked_emplace_back(3) += 1;
  v.push_back(value);
  v.erase(v.begin());
  v.insert(v.begin(), 0);
  v.pop_back();
  return v == V{0, 2, 4} && erase(v, 2) == 1 && v == V{0, 4} &&
         v.with_capacity<2>().full();
}
CHECK(does_what_a_vector_does());

static_assert(std::is_trivially_copyable_v<V>);

static bool keeps_only_what_lives() {
  {
    ctc::inplace_vector<counted, 4> v;
    v.try_emplace_back(1);
    v.unchecked_emplace_back(2);
    const auto copy = v;
    if (counted::alive != 4) {
      return false;
    }
  }
  return counted::alive == 0;
}
CHECK_RUNNING(keeps_only_what_lives());

#if __cplusplus >= 202002L
static_assert(ctc::shrunk<V{1, 2}>().capacity() == 2);
static_assert(same_argument<V{1, 2}, V{1, 2}>);
#endif

int main() { return check::all(); }
