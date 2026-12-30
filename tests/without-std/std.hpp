// All that ctc needs from std, as somebody without a standard library has to
// write it. The compiler knows these names and expects them to look like this.
#ifndef CTC_TESTS_WITHOUT_STD_STD_HPP
#define CTC_TESTS_WITHOUT_STD_STD_HPP

namespace std {

template <class T> class initializer_list {
  const T *first_ = nullptr;
  decltype(sizeof(0)) size_ = 0;

  constexpr initializer_list(const T *first, decltype(sizeof(0)) size) noexcept
      : first_(first), size_(size) {}

public:
  constexpr initializer_list() noexcept = default;
  constexpr decltype(sizeof(0)) size() const noexcept { return size_; }
  constexpr const T *begin() const noexcept { return first_; }
  constexpr const T *end() const noexcept { return first_ + size_; }
};

enum class byte : unsigned char {};

#if CTC_STANDARD <= 201703L
struct input_iterator_tag {};
struct forward_iterator_tag : input_iterator_tag {};
struct bidirectional_iterator_tag : forward_iterator_tag {};
struct random_access_iterator_tag : bidirectional_iterator_tag {};
#endif

} // namespace std

#if CTC_STANDARD > 202302L
constexpr void *operator new(decltype(sizeof(0)) /*size*/,
                             void *place) noexcept {
  return place;
}
#endif

#endif
