// This file is compiled twice, as C++17 and as C++20. STANDARD belongs to the
// names of its functions.
#include "part.hpp"

template <> void add<STANDARD>(everything &all, int number) {
  all.array[0] += number;
  all.vector.push_back(number);
  all.owners.emplace_back(number);
  all.string += ctc::to_string(number);
  all.deque.push_front(number);
  all.list.push_back(number);
  all.forward_list.push_front(number);
  all.set.insert(number);
  all.map[ctc::string<8>(ctc::to_string(number))] = number;
  all.unordered_set.insert(number);
  all.unordered_map[ctc::string<8>(ctc::to_string(number))] = number;
  all.priority_queue.push(number);
  all.function = [number](int x) { return x + number; };
}

template <> int sum<STANDARD>(const everything &all) {
  int found = all.array[0] + all.priority_queue.top() + all.function(0);
  const auto add_all = [&found](const auto &numbers) {
    for (const int one : numbers) {
      found += one;
    }
  };
  add_all(all.vector);
  add_all(all.deque);
  add_all(all.list);
  add_all(all.forward_list);
  add_all(all.set);
  add_all(all.unordered_set);
  for (const owner &one : all.owners) {
    found += *one.value;
  }
  for (const auto &one : all.map) {
    found += one.second;
  }
  for (const auto &one : all.unordered_map) {
    found += one.second;
  }
  return found + static_cast<int>(all.string.size());
}

template <> ctc::size_t size_of_everything<STANDARD>() {
  return sizeof(everything);
}
