#include <ctc/queue.hpp>
#include <ctc/stack.hpp>

#include "check.hpp"
#include "elements.hpp"

#include <type_traits>
#if __cplusplus >= 202002L
#include <compare>
#endif

constexpr ctc::stack<int, 4> stacked() {
  ctc::stack<int, 4> s;
  s.push(1);
  s.push(2);
  s.emplace(3);
  s.pop();
  return s;
}
CHECK(stacked().size() == 2 && stacked().top() == 2 && !stacked().full() &&
      stacked().capacity() == 4 && ctc::stack<int, 4>().empty());
CHECK(stacked() == ctc::stack<int, 4>(ctc::vector<int, 4>{1, 2}) &&
      ctc::stack<int, 4>() < stacked());

constexpr ctc::queue<int, 4> queued() {
  ctc::queue<int, 4> q;
  for (int i = 0; i < 9; ++i) {
    if (q.full()) {
      q.pop();
    }
    q.push(i);
  }
  return q;
}
CHECK(queued().front() == 5 && queued().back() == 8 && queued().size() == 4 &&
      queued() == ctc::queue<int, 4>(ctc::deque<int, 4>{5, 6, 7, 8}));

struct greater {
  constexpr bool operator()(int a, int b) const { return b < a; }
};
/// All elements in the order in which they come out.
template <class Queue> constexpr ctc::vector<int, 9> drained(Queue queue) {
  ctc::vector<int, 9> all;
  for (; !queue.empty(); queue.pop()) {
    all.push_back(queue.top());
  }
  return all;
}
constexpr int numbers[]{3, 1, 4, 1, 5, 9, 2, 6};
CHECK(drained(ctc::priority_queue<int, 9>(numbers, numbers + 8)) ==
      ctc::vector<int, 8>{9, 6, 5, 4, 3, 2, 1, 1});
CHECK(drained(ctc::priority_queue<int, 9, greater>(numbers, numbers + 8)) ==
      ctc::vector<int, 8>{1, 1, 2, 3, 4, 5, 6, 9});
CHECK(drained(ctc::priority_queue<int, 9>()).empty());
// Here a heap that is made from the end would hide 8 below 1, if 9 went further
// up than to where it began.
constexpr int hidden[]{1, 5, 9, 2, 4, 8, 3};
CHECK(drained(ctc::priority_queue<int, 9>(hidden, hidden + 7)) ==
      ctc::vector<int, 7>{9, 8, 5, 4, 3, 2, 1});

constexpr int largest() {
  ctc::priority_queue<int, 4> q;
  q.push(3);
  q.emplace(8);
  q.push(1);
  q.pop();
  return q.top();
}
CHECK(largest() == 3);

/// All of them as parts of something else.
struct parts {
  ctc::stack<int, 8> s;
  ctc::queue<int, 4> q;
  ctc::priority_queue<int, 8> p;
};
constexpr int tops() {
  parts all;
  for (const int i : {4, 7, 2}) {
    all.s.push(i);
    all.q.push(i);
    all.p.push(i);
  }
  all.p.push_range(all.q.c);
  all.s.push_range(all.q.c);
  return all.s.top() * 100 + all.q.front() * 10 + all.p.top();
}
CHECK(tops() == 247);

static_assert(std::is_same_v<decltype(ctc::stack(ctc::vector<int, 4>{})),
                             ctc::stack<int, 4>> &&
              std::is_same_v<decltype(ctc::queue(ctc::deque<int, 4>{})),
                             ctc::queue<int, 4>>);
#if __cplusplus >= 202002L
static_assert(
    same_argument<stacked(), ctc::stack<int, 4>(ctc::vector<int, 4>{1, 2})> &&
    std::three_way_comparable<ctc::queue<int, 4>>);
#endif

bool elements_that_only_move() {
  ctc::priority_queue<only_moves, 8> q;
  for (const int i : {3, 1, 4, 1, 5}) {
    q.push(only_moves(i));
  }
  int all = 0;
  for (; !q.empty(); q.pop()) {
    all = all * 10 + q.top().value();
  }
  ctc::queue<only_moves, 2> two;
  two.emplace(7);
  two.push(only_moves(8));
  two.pop();
  return all == 54311 && two.front().value() == 8;
}
CHECK_RUNNING(elements_that_only_move());

int main() { return check::all(); }
