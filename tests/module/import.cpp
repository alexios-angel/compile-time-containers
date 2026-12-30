// A program that has ctc from the module, and includes nothing.
import ctc;

constexpr auto squares = [] {
  ctc::map<int, int, 8> made;
  for (int i = 1; i < 6; ++i) {
    made[i] = i * i;
  }
  return made;
}();
static_assert(squares.at(5) == 25);

int main() {
  ctc::vector<int, 8> numbers{1, 2, 3};
  numbers.push_back(static_cast<int>(squares.size()));
  ctc::basic_string<char, 8> text{"abc"};
  text.push_back('d');
  return numbers.back() == 5 && text == "abcd" ? 0 : 1;
}
