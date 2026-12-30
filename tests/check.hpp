// What a test states with CHECK(...) has to be true twice: while the test
// compiles, and again when it runs, because the containers go other ways then.
#ifndef CTC_TESTS_CHECK_HPP
#define CTC_TESTS_CHECK_HPP

#include <cstdio>

namespace check {

struct statement {
  const char *file;
  int line;
  const char *text;
  bool (*holds)();
  const statement *next;

  static inline const statement *last = nullptr;
  statement(const char *in_file, int in_line, const char *as_text,
            bool (*test)())
      : file(in_file), line(in_line), text(as_text), holds(test), next(last) {
    last = this;
  }
};

/// What stands in front of a statement when it runs. The compiler works out a
/// chain of && by itself where it can, and only its last part would ever run.
/// It doesn't do that with an operator that isn't its own.
struct chain {
  bool holds = true;
  template <class T> chain operator&&(const T &next) const {
    return {holds && static_cast<bool>(next)};
  }
  explicit operator bool() const { return holds; }
};

/// Runs what a test states, and gives what its main() has to return.
inline int all() {
  int failed = 0;
  for (const statement *one = statement::last; one != nullptr;
       one = one->next) {
    if (!one->holds()) {
      std::printf("%s:%d: this isn't true when it runs: %s\n", one->file,
                  one->line, one->text);
      ++failed;
    }
  }
  return failed == 0 ? 0 : 1;
}

} // namespace check

#define CHECK_JOIN(a, b) a##b
#define CHECK_NAME(line) CHECK_JOIN(statement_, line)

/// Only when the test runs: for what the compiler can't work out.
#define CHECK_RUNNING(...)                                                     \
  static const check::statement CHECK_NAME(__LINE__)(                          \
      __FILE__, __LINE__, #__VA_ARGS__,                                        \
      [] { return static_cast<bool>(check::chain() && __VA_ARGS__); })

/// While compiling and when the test runs.
#define CHECK(...)                                                             \
  static_assert(__VA_ARGS__);                                                  \
  CHECK_RUNNING(__VA_ARGS__)

#endif
