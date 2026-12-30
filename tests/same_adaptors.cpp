// ctc::stack, ctc::queue and ctc::priority_queue do what those of std do.
#include <ctc/queue.hpp>
#include <ctc/stack.hpp>

#include <queue>
#include <stack>

#include "same.hpp"

template <class T> using stack = ctc::stack<T, same::capacity>;
template <class T> using std_stack = std::stack<T>;
template <class T> using queue = ctc::queue<T, same::capacity>;
template <class T> using std_queue = std::queue<T>;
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
