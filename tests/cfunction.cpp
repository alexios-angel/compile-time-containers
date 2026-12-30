#include <ctc/cfunction.hpp>

#include "check.hpp"
#include "elements.hpp"

#include <type_traits>

using F = ctc::cfunction<int(int)>;

int twice(int x) { return 2 * x; }

CTC_CONSTEXPR_20 bool calls_copies_and_moves() {
  int base = 40;
  F add([base](int x) { return base + x; });
  F copy = add, empty;
  if (empty || !add || add(2) != 42 || copy(3) != 43) {
    return false;
  }
  F moved = static_cast<F &&>(copy);
  empty = add;
  add = [](int x) { return x * 3; };
  swap(moved, add);
  F &itself = moved;
  moved = static_cast<F &&>(itself);
  return empty(1) == 41 && add(1) == 41 && moved(2) == 6 && add != nullptr &&
         !(moved == nullptr);
}
CTC_CONSTEXPR_20 bool can_be_emptied() {
  F f([](int x) { return x; });
  f = nullptr;
  return !f && F(nullptr) == nullptr && F() == nullptr;
}
CTC_CONSTEXPR_20 bool hands_references_on() {
  int value = 37;
  const ctc::cfunction<void(int &)> add([](int &x) { x += 5; });
  add(value);
  return value == 42;
}
#if __cplusplus >= 202002L
CHECK(calls_copies_and_moves());
CHECK(can_be_emptied());
CHECK(hands_references_on());
#else
CHECK_RUNNING(calls_copies_and_moves());
CHECK_RUNNING(can_be_emptied());
CHECK_RUNNING(hands_references_on());
#endif
CHECK_RUNNING(F(twice)(21) == 42 && F(&twice)(21) == 42 &&
              !F(static_cast<int (*)(int)>(nullptr)));

static_assert(std::is_same_v<F::result_type, int> &&
              std::is_constructible_v<F, int (*)(int)> &&
              std::is_constructible_v<F, long (*)(long)>);
static_assert(!std::is_constructible_v<F, int> &&
              !std::is_constructible_v<F, int (*)(int *)> &&
              !std::is_constructible_v<F, void (*)(int)>);
constexpr auto same = [](int x) { return x; };
static_assert(std::is_same_v<decltype(ctc::cfunction(twice)), F> &&
              std::is_same_v<decltype(ctc::cfunction(same)), F>);
static_assert(std::is_constructible_v<ctc::cfunction<void(int)>, int (*)(int)>);

/// What a function keeps is copied and destroyed as often as it was made,
/// wherever it is.
template <int Size> bool lives_of_what_is_kept() {
  struct kept {
    counted one{Size};
    int more[Size]{};
    int operator()(int x) const { return x + one.value + more[0]; }
  };
  {
    F a{kept()}, b = a, c = static_cast<F &&>(a);
    b = c;
    swap(a, b);
    if (b || a(1) != Size + 1 || c(2) != Size + 2 || counted::alive != 2) {
      return false;
    }
  }
  return counted::alive == 0;
}
CHECK_RUNNING(lives_of_what_is_kept<1>());
CHECK_RUNNING(lives_of_what_is_kept<100>());

int main() { return check::all(); }
