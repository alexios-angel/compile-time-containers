#include <ctc/bitset.hpp>

#include "check.hpp"
#include "elements.hpp"

#include <sstream>
#include <string>
#include <string_view>

using B = ctc::bitset<12>;
using Large = ctc::bitset<130>;

CHECK(B().none() && B(5).count() == 2 && B(0xFFFFF).all() && B(1).any() &&
      B::size() == 12 && !B(5).none() && !B(5).all());
CHECK(B("101") == B(5) && B("xyx", 3, 'y', 'x') == B(5) &&
      B("1010", 2) == B(2) && B("000000000001111") == B(1) &&
      B(std::string_view("00101"), 2) == B(5) &&
      B(ctc::string<4>("1010"), 1, 2) == B(1));
CHECK(B(5).to_string() == "000000000101" &&
      ctc::bitset<3>(5).to_string('.', '#') == "#.#");
CHECK((B(6) & B(3)) == B(2) && (B(6) | B(3)) == B(7) && (B(6) ^ B(3)) == B(5) &&
      ~B(0xFF0) == B(0xF) && B(1) != B(2));
CHECK((B(5) << 1) == B(10) && (B(5) >> 1) == B(2) &&
      (B(0xFFF) << 11) == B(0x800) && (B(5) << 12) == B() &&
      (B(5) >> 12) == B() && (B(5) << 200) == B() && (B(5) << 0) == B(5) &&
      (B(5) >> 0) == B(5));
CHECK(B(5).to_ullong() == 5 && B(5).to_ulong() == 5 && B(5).test(2) &&
      !B(5)[1]);

constexpr bool changes() {
  B b;
  b.set(3).set(4, true).set(5, false).flip(0);
  b[1] = b[3];
  b[2].flip();
  b[2] = !b[2];
  const bool is_right = b == B(0b11011) && ~b[2] && b[3];
  return is_right && b.reset(0).flip() == ~B(0b11010) && b.set().all() &&
         b.reset().none();
}
CHECK(changes());

constexpr bool goes_over_words() {
  Large b;
  b.set(0).set(63).set(64).set(129);
  const Large up = b << 1, far = b << 65, down = b >> 64, back = far >> 65;
  Large same = b;
  same &= ~Large();
  same |= Large(1);
  same ^= Large();
  return b.count() == 4 && up.test(1) && up.test(64) && up.test(65) &&
         up.count() == 3 && far.test(65) && far.test(128) && far.test(129) &&
         far.count() == 3 && down.test(0) && down.test(65) &&
         down.count() == 2 && back.count() == 3 && back.test(64) && same == b &&
         (~b).count() == 126 && (b >> 129) == Large(1) &&
         (b << 65 >> 65) == (Large(1) | (Large(1) << 63) | (Large(1) << 64));
}
CHECK(goes_over_words());

constexpr bool shifts_like_single_bits(const Large &b, ctc::size_t by) {
  const Large up = b << by, down = b >> by;
  for (ctc::size_t i = 0; i < 130; ++i) {
    if (up[i] != (i >= by && b[i - by]) ||
        down[i] != (i + by < 130 && b[i + by])) {
      return false;
    }
  }
  return true;
}
constexpr bool shifts_like_single_bits() {
  Large b;
  for (ctc::size_t i = 0; i < 130; i += 7) {
    b.set(i);
  }
  for (ctc::size_t by = 0; by < 140; by += 13) {
    if (!shifts_like_single_bits(b, by)) {
      return false;
    }
  }
  return true;
}
CHECK(shifts_like_single_bits());
CHECK(ctc::bitset<0>().all() && ctc::bitset<0>().none() &&
      ctc::bitset<0>(7) == ctc::bitset<0>() && ctc::bitset<64>(~0ULL).all() &&
      ctc::bitset<0>().to_string().empty());

static bool reads_and_writes() {
  std::stringstream stream;
  stream << B(5) << ' ' << B(3) << "x11";
  B first, second, third;
  stream >> first >> second;
  const bool stopped = stream.peek() == 'x' && !(stream >> third);
  std::istringstream short_one("101");
  short_one >> third;
  std::istringstream enough("1011");
  ctc::bitset<4> whole;
  enough >> whole;
  return stopped && whole == ctc::bitset<4>(11) && !enough.eof() &&
         first == B(5) && second == B(3) && third == B(5) && short_one.eof() &&
         !short_one.fail();
}
CHECK_RUNNING(reads_and_writes());

#if __cplusplus >= 202002L
static_assert(same_argument<B("101"), B(5)>);
constexpr Large without_a_word() {
  return Large().set(3).set(70).set(129).reset(3).reset(70);
}
static_assert(same_argument<without_a_word(), Large().set(129)>);
#endif

int main() { return check::all(); }
