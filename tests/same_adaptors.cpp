// ctc::stack, ctc::queue and ctc::priority_queue do what those of std do.
#include <ctc/queue.hpp>
#include <ctc/stack.hpp>

#include <queue>
#include <stack>

#include "same.hpp"

#if defined(__GLIBCXX__) && __cplusplus > 201703L && defined(__clang__) &&     \
    __clang_major__ == 16
// clang 16 finds each comparison twice in the stack and the queue of GCC's
// library. So it compares what is inside of them.
template <class Adaptor> struct open : Adaptor {
  friend bool operator==(const open &a, const open &b) { return a.c == b.c; }
  friend bool operator<(const open &a, const open &b) { return a.c < b.c; }
  friend bool operator<=(const open &a, const open &b) { return a.c <= b.c; }
  friend bool operator>(const open &a, const open &b) { return a.c > b.c; }
  friend bool operator>=(const open &a, const open &b) { return a.c >= b.c; }
};
#else
template <class Adaptor> using open = Adaptor;
#endif

template <class T> using stack = ctc::stack<T, same::capacity>;
template <class T> using std_stack = open<std::stack<T>>;
template <class T> using queue = ctc::queue<T, same::capacity>;
template <class T> using std_queue = open<std::queue<T>>;
template <class T>
using priority_queue = ctc::priority_queue<T, same::capacity>;
template <class T> using std_priority_queue = std::priority_queue<T>;

int main() {
  return same::holds_for_all<same::stack_driver, stack, std_stack>("stack") &&
                 same::holds_for_all<same::queue_driver, queue, std_queue>(
                     "queue") &&
                 same::holds_for_all<same::priority_queue_driver,
                                     priority_queue, std_priority_queue>(
                     "priority_queue")
             ? 0
             : 1;
}
