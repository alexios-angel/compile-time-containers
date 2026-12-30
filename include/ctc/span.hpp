#ifndef CTC_SPAN_HPP
#define CTC_SPAN_HPP

#include "iterator.hpp"

namespace ctc {

/// The size of a span that only knows it at run time.
CTC_EXPORT inline constexpr size_t dynamic_extent = static_cast<size_t>(-1);

CTC_EXPORT template <class T, size_t Extent = dynamic_extent> struct span;

namespace detail {

/// How many elements a span has. If its type says so, it doesn't keep it.
template <size_t Extent> struct extent_of {
  constexpr extent_of(size_t count) {
    CTC_REQUIRE(count == Extent, "ctc: a span of this type has another size");
  }
  static constexpr size_t size_ = Extent;
};
template <> struct extent_of<dynamic_extent> {
  size_t size_;
};

template <class Pointer> struct pointed_at {};
template <class T> struct pointed_at<T *> {
  using type = T;
};
/// The type of the elements that a range has side by side.
template <class Range>
using element_of = typename pointed_at<decltype(some<Range &>().data())>::type;

/// Elements can be seen as they are or as const ones, and those of a range that
/// dies at once only as const ones.
template <class From, class To>
inline constexpr bool can_be_seen_as =
    is_same<From, To> || is_same<const From, To>;
template <class Range, class To>
inline constexpr bool lives_on = is_same<const To, To>;
template <class Range, class To>
inline constexpr bool lives_on<Range &, To> = true;

template <class T> inline constexpr bool is_span = false;
template <class T, size_t Extent>
inline constexpr bool is_span<span<T, Extent>> = true;

} // namespace detail

/// std::span, which C++17 doesn't have: looks at elements that lie side by side
/// somewhere else.
CTC_EXPORT template <class T, size_t Extent>
struct span : detail::extent_of<Extent> {
  using element_type = T;
  using value_type = typename detail::without_const<T>::type;
  using size_type = size_t;
  using difference_type = detail::ptrdiff_t;
  using pointer = T *;
  using const_pointer = const T *;
  using reference = T &;
  using const_reference = const T &;
  using iterator = T *;
  using const_iterator = const T *;
  using reverse_iterator = ctc::reverse_iterator<iterator>;
  using const_reverse_iterator = ctc::reverse_iterator<const_iterator>;
  using count = detail::extent_of<Extent>;
  static constexpr size_t extent = Extent;

  T *data_ = nullptr;

  template <size_t E = Extent,
            class = detail::when<E == 0 || E == dynamic_extent>>
  constexpr span() noexcept : count{0} {}
  constexpr span(T *from, size_t many) : count{many}, data_(from) {}
  template <class End, class = detail::when<!detail::is_whole_number<End>>>
  constexpr span(T *from, End upto)
      : count{static_cast<size_t>(upto - from)}, data_(from) {}
  template <class U, size_t M,
            class = detail::when<detail::can_be_seen_as<U, T> &&
                                 (Extent == dynamic_extent || Extent == M)>>
  constexpr span(U (&all)[M]) noexcept : count{M}, data_(all) {}
  template <class U, size_t M,
            class = detail::when<detail::can_be_seen_as<U, T> &&
                                 (Extent == dynamic_extent ||
                                  M == dynamic_extent || Extent == M) &&
                                 !(detail::is_same<U, T> && Extent == M)>>
  constexpr span(const span<U, M> &other)
      : count{other.size()}, data_(other.data()) {}
  /// From everything that has data() and size().
  template <class Range,
            class = detail::when<
                !detail::is_span<detail::bare<Range>> &&
                detail::can_be_seen_as<detail::element_of<Range>, T> &&
                detail::lives_on<Range, T>>>
  // NOLINTNEXTLINE(bugprone-forwarding-reference-overload): not for spans
  constexpr span(Range &&range) : count{range.size()}, data_(range.data()) {}

  constexpr T *data() const noexcept { return data_; }
  constexpr size_t size() const noexcept { return this->size_; }
  constexpr size_t size_bytes() const noexcept { return size() * sizeof(T); }
  [[nodiscard]] constexpr bool empty() const noexcept { return size() == 0; }

  constexpr T *begin() const noexcept { return data_; }
  constexpr T *end() const noexcept { return data_ + size(); }
  constexpr const T *cbegin() const noexcept { return begin(); }
  constexpr const T *cend() const noexcept { return end(); }
  constexpr reverse_iterator rbegin() const noexcept {
    return reverse_iterator(end());
  }
  constexpr reverse_iterator rend() const noexcept {
    return reverse_iterator(begin());
  }
  constexpr const_reverse_iterator crbegin() const noexcept {
    return const_reverse_iterator(end());
  }
  constexpr const_reverse_iterator crend() const noexcept {
    return const_reverse_iterator(begin());
  }

  constexpr T &operator[](size_t index) const {
    CTC_REQUIRE(index < size(), "ctc: there is no element with this index");
    return data_[index];
  }
  constexpr T &at(size_t index) const { return (*this)[index]; }
  constexpr T &front() const { return (*this)[0]; }
  constexpr T &back() const { return (*this)[size() - 1]; }

  /// The first elements.
  constexpr span<T> first(size_t many) const { return subspan(0, many); }
  /// The last elements.
  constexpr span<T> last(size_t many) const {
    CTC_REQUIRE(many <= size(), "ctc: the span is shorter than this");
    return subspan(size() - many, many);
  }
  /// Some elements from the middle, or all that follow.
  constexpr span<T> subspan(size_t from, size_t many = dynamic_extent) const {
    const bool are_here =
        from <= size() && (many == dynamic_extent || many <= size() - from);
    CTC_REQUIRE(are_here, "ctc: the span is shorter than this");
    return {data_ + from, many == dynamic_extent ? size() - from : many};
  }
  template <size_t Many> constexpr span<T, Many> first() const {
    return {first(Many).data(), Many};
  }
  template <size_t Many> constexpr span<T, Many> last() const {
    return {last(Many).data(), Many};
  }
  template <size_t From, size_t Many = dynamic_extent>
  constexpr auto subspan() const {
    constexpr size_t rest =
        Extent == dynamic_extent ? dynamic_extent : Extent - From;
    const span<T> part = subspan(From, Many);
    return span<T, (Many == dynamic_extent ? rest : Many)>(part.data(),
                                                           part.size());
  }
};

template <class T, size_t M> span(T (&)[M]) -> span<T, M>;
template <class T, class End> span(T *, End) -> span<T>;
template <class Range> span(Range &&) -> span<detail::element_of<Range>>;

namespace detail {
template <class Byte, class T, size_t Extent>
auto bytes_of(span<T, Extent> from) noexcept {
  constexpr size_t many =
      Extent == dynamic_extent ? dynamic_extent : Extent * sizeof(T);
  return span<Byte, many>(reinterpret_cast<Byte *>(from.data()),
                          from.size_bytes());
}
} // namespace detail

/// The bytes of the elements.
CTC_EXPORT template <class T, size_t Extent>
auto as_bytes(span<T, Extent> from) noexcept {
  return detail::bytes_of<const std::byte>(from);
}
CTC_EXPORT template <class T, size_t Extent>
auto as_writable_bytes(span<T, Extent> from) noexcept {
  return detail::bytes_of<std::byte>(from);
}

} // namespace ctc

#endif
