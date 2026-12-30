// Every container in a few lines. Each function runs twice: the compiler works
// out what it gives, and the program does it once more.
#include <ctc.hpp>

#include <iostream>

constexpr int row_of_numbers() {
  ctc::vector<int, 10> v{3, 1, 2};
  v.push_back(4);
  v.emplace_back(5);
  v.insert(v.begin(), 0); // 0 3 1 2 4 5
  v.erase(v.begin() + 1); // 0 1 2 4 5
  v.pop_back();           // 0 1 2 4
  v.resize(6, 7);         // 0 1 2 4 7 7
  int sum = 0;
  for (const int x : v) {
    sum += x;
  }
  v.assign(3, 9); // 9 9 9
  return sum * 10 + static_cast<int>(v.size()) + v.data()[2];
}
static_assert(row_of_numbers() == 222);

constexpr int both_ends() {
  ctc::deque<int, 4> d{2, 3};
  d.push_front(1); // 1 2 3
  d.push_back(4);  // 1 2 3 4
  d.pop_front();   // 2 3 4
  return d.front() * 100 + d[1] * 10 + d.back();
}
static_assert(both_ends() == 234);

constexpr int fixed_size() {
  ctc::array<int, 3> a{};
  a.fill(7);
  a[1] = 5;
  return a.front() + a[1] + a.at(2);
}
static_assert(fixed_size() == 19);

constexpr int links() {
  ctc::list<int, 9> odd{1, 3, 5, 5}, even{2, 4};
  odd.unique();                  // 1 3 5
  odd.merge(even);               // 1 2 3 4 5, and even is empty
  even.push_back(9);             // 9
  odd.splice(odd.begin(), even); // 9 1 2 3 4 5
  odd.sort();                    // 1 2 3 4 5 9
  odd.reverse();                 // 9 5 4 3 2 1
  odd.remove_if([](int x) { return x % 2 == 0; }); // 9 5 3 1

  ctc::forward_list<int, 9> f{1, 2, 3};
  f.insert_after(f.begin(), 7); // 1 7 2 3
  f.erase_after(f.begin());     // 1 2 3
  return odd.front() * 100 + static_cast<int>(odd.size()) * 10 + f.front();
}
static_assert(links() == 941);

constexpr auto text() {
  ctc::string<32> s = "containers";
  s.append(" of ").append("letters");
  s.replace(0, 10, "Boxes");
  if (s.starts_with("Boxes") && s.contains("of") && s.compare("A") > 0) {
    s += '!';
  }
  s.insert(s.size() - 1, s.substr(5, 3)); // Boxes of letters of!
  return s;
}
static_assert(text() == "Boxes of letters of!");
static_assert(text().view().substr(0, 5) == ctc::make_string("Boxes"));

constexpr int sorted() {
  ctc::set<int, 8> primes{7, 2, 5, 3, 2}; // 2 3 5 7
  ctc::map<char, int, 8> count;
  for (const char letter : ctc::string_view("letters")) {
    ++count[letter];
  }
  count.try_emplace('t', 100);    // there is one already, so it stays 2
  count.insert_or_assign('x', 5); // this would change it
  count.insert(ctc::make_pair('y', 6));

  ctc::multimap<int, char, 4> several{{1, 'a'}, {2, 'b'}, {1, 'c'}};
  const auto ones = several.equal_range(1);
  return *primes.lower_bound(4) * 1000 + *primes.upper_bound(5) * 100 +
         count.at('t') * 10 + static_cast<int>(ones.second - ones.first);
}
static_assert(sorted() == 5722);

/// An order and a hash of one's own go where they go in std.
struct by_last_digit {
  constexpr bool operator()(int a, int b) const { return a % 10 < b % 10; }
};
struct last_digit {
  constexpr ctc::size_t operator()(int x) const {
    return static_cast<ctc::size_t>(x % 10);
  }
};
constexpr int orders() {
  const ctc::set<int, 4, by_last_digit> digits{21, 5, 13};
  const ctc::set<int, 4, ctc::less> usual{21, 5, 13};
  const ctc::unordered_set<int, 4, last_digit, ctc::equal_to> found{21, 5, 13};
  return *digits.begin() * 100 + *usual.begin() * 10 +
         (found.contains(13) ? 1 : 0);
}
static_assert(orders() == 2151);
static_assert(ctc::hash()(ctc::string_view("a")) !=
              ctc::hash()(ctc::string_view("b")));

constexpr int one_at_a_time() {
  ctc::stack<int, 4> last_in;
  ctc::queue<int, 4> first_in;
  ctc::priority_queue<int, 4> largest;
  for (const int x : {2, 3, 1}) {
    last_in.push(x);
    first_in.push(x);
    largest.push(x);
  }
  largest.pop(); // the 3 is gone
  return last_in.top() * 100 + first_in.front() * 10 + largest.top();
}
static_assert(one_at_a_time() == 122);

constexpr int more_room() {
  ctc::vector<int, 2> small_one{1, 2};
  auto large = small_one.with_capacity<100>();
  large.push_back(3);
  ctc::vector<int, 2> other{8, 9};
  small_one.swap(other);
  other.clear();
  return static_cast<int>(large.capacity() + large.size()) + small_one.front() +
         static_cast<int>(other.size());
}
static_assert(more_room() == 111);

int main() {
  std::cout << row_of_numbers() << ' ' << both_ends() << ' ' << fixed_size()
            << ' ' << links() << ' ' << sorted() << ' ' << orders() << ' '
            << one_at_a_time() << ' ' << more_room() << '\n'
            << text().c_str() << '\n';
}
