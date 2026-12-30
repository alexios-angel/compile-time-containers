// Elements side by side: what vector, inplace_vector, string and deque are made
// of.
#ifndef CTC_ROW_HPP
#define CTC_ROW_HPP

#include "sequence.hpp"

namespace ctc::detail {

/// How the places of a row follow each other.
enum class shape : unsigned char {
  line, // from the first one on
  text, // the same, with a terminator behind the last element
  ring, // from any one on, and after the last one comes the first
};

template <bool Moves> struct first_place {
  size_t first_ = 0;
};
template <> struct first_place<false> {
  static constexpr size_t first_ = 0;
};

/// An iterator of a ring. It counts on behind the last place, and only looks
/// for the real one when somebody wants the element. So no step of a loop has
/// to wait for the one before.
template <class Ring, class T>
struct ring_iterator : jumps<ring_iterator<Ring, T>> {
  using value_type = typename without_const<T>::type;
  using difference_type = ptrdiff_t;
  using reference = T &;
  using pointer = T *;

  Ring *ring = nullptr;
  size_t place = 0;

  constexpr ring_iterator() = default;
  constexpr ring_iterator(Ring *of, size_t at) : ring(of), place(at) {}
  template <class Other, class = when<is_same<const Other, Ring>>>
  constexpr ring_iterator(const ring_iterator<Other, value_type> &other)
      : ring(other.ring), place(other.place) {}

  constexpr T &operator*() const {
    return ring->places_.items[Ring::wrapped_(place)];
  }
  constexpr T *operator->() const { return __builtin_addressof(**this); }
  constexpr ring_iterator &operator++() {
    ++place;
    return *this;
  }
  constexpr ring_iterator &operator--() {
    --place;
    return *this;
  }
  constexpr ring_iterator &operator+=(ptrdiff_t by) {
    place += static_cast<size_t>(by);
    return *this;
  }
  friend constexpr bool operator==(const ring_iterator &a,
                                   const ring_iterator &b) {
    return Ring::wrapped_(a.place) == Ring::wrapped_(b.place);
  }
  friend constexpr ptrdiff_t operator-(const ring_iterator &a,
                                       const ring_iterator &b) {
    return static_cast<ptrdiff_t>(a.ring->index_(a.place)) -
           static_cast<ptrdiff_t>(b.ring->index_(b.place));
  }
};

template <class Kind, class Self, class T, size_t N, shape Shape> struct row;
template <class Kind, class Self, class T, size_t N, shape Shape>
using row_base = choose<
    Shape == shape::ring,
    with_front<
        sequence<Kind, Self, T, ring_iterator<row<Kind, Self, T, N, Shape>, T>,
                 ring_iterator<const row<Kind, Self, T, N, Shape>, const T>>,
        T>,
    sequence<Kind, Self, T, T *, const T *>>;

/// Elements side by side: what vector, inplace_vector, string and deque are
/// made of. A ring has one more place than it has elements, so that its begin
/// and its end are never the same place.
template <class Kind, class Self, class T, size_t N, shape Shape>
struct CTC_EMPTY_BASES row : row_base<Kind, Self, T, N, Shape>,
                             first_place<Shape == shape::ring> {
  static constexpr bool is_ring = Shape == shape::ring;
  static constexpr bool at_once = spare_of<T> != spare::nothing;
  static constexpr size_t room = Shape == shape::line ? N : N + 1;
  using base = row_base<Kind, Self, T, N, Shape>;
  using iterator = typename base::iterator;
  using const_iterator = typename base::const_iterator;

  size_t size_ = 0;
  places<T, room> places_ = places<T, room>::make();

  constexpr iterator begin() noexcept {
    if constexpr (is_ring) {
      return {this, this->first_};
    } else {
      return places_.items;
    }
  }
  constexpr const_iterator begin() const noexcept {
    if constexpr (is_ring) {
      return {this, this->first_};
    } else {
      return places_.items;
    }
  }
  constexpr iterator end() noexcept {
    if constexpr (is_ring) {
      return {this, this->first_ + size_};
    } else {
      return places_.items + size_;
    }
  }
  constexpr const_iterator end() const noexcept {
    if constexpr (is_ring) {
      return {this, this->first_ + size_};
    } else {
      return places_.items + size_;
    }
  }
  /// Only for elements that lie side by side. It is here and not in a base,
  /// because while compiling, MSVC doesn't find the way from there if the
  /// container is an element of an array, and comparisons of texts need it.
  template <shape S = Shape, class = when<S != shape::ring>>
  constexpr T *data() noexcept {
    return places_.items;
  }
  template <shape S = Shape, class = when<S != shape::ring>>
  constexpr const T *data() const noexcept {
    return places_.items;
  }
  constexpr size_t size() const noexcept { return size_; }
  [[nodiscard]] constexpr bool empty() const noexcept { return size_ == 0; }
  /// How many elements there is room for.
  static constexpr size_t capacity() noexcept { return N; }
  static constexpr void reserve(size_t count) {
    CTC_REQUIRE(count <= N, "ctc: more elements than the capacity");
  }
  static constexpr void shrink_to_fit() noexcept {}

  constexpr T &operator[](size_t index) {
    CTC_REQUIRE(index < size_, "ctc: there is no element with this index");
    return places_.items[is_ring ? place_(index) : index];
  }
  constexpr const T &operator[](size_t index) const {
    CTC_REQUIRE(index < size_, "ctc: there is no element with this index");
    return places_.items[is_ring ? place_(index) : index];
  }
  constexpr T &at(size_t index) { return (*this)[index]; }
  constexpr const T &at(size_t index) const { return (*this)[index]; }
  /// The first element. There has to be one.
  constexpr T &front() {
    CTC_REQUIRE(size_ > 0, "ctc: the container is empty");
    return places_.items[this->first_];
  }
  constexpr const T &front() const {
    CTC_REQUIRE(size_ > 0, "ctc: the container is empty");
    return places_.items[this->first_];
  }
  /// The last element. There has to be one.
  constexpr T &back() { return (*this)[size_ - 1]; }
  constexpr const T &back() const { return (*this)[size_ - 1]; }

  /// Makes the new last element from arguments.
  template <class... Arguments>
  constexpr T &emplace_back(Arguments &&...arguments) {
    add_(static_cast<Arguments &&>(arguments)...);
    return element_(size_ - 1);
  }
  /// Takes the last element away. There has to be one.
  constexpr void pop_back() {
    CTC_REQUIRE(size_ > 0, "ctc: the container is empty");
    cut_(size_ - 1);
  }
  /// Takes all elements away.
  constexpr void clear() noexcept { cut_(0); }
  /// Takes elements away at the end, or adds new ones, until there are so many.
  constexpr void resize(size_t count) {
    if (count < size_) {
      return cut_(count);
    }
    append_(count - size_);
  }
  constexpr void resize(size_t count, const T &value) {
    if (count < size_) {
      return cut_(count);
    }
    append_(count - size_, value);
  }

  using base::erase;
  using base::insert;
  template <class... Arguments>
  constexpr iterator emplace(const_iterator where, Arguments &&...arguments) {
    const size_t at = number_of_(where);
    emplace_at_(at, static_cast<Arguments &&>(arguments)...);
    return iterator_at_(at);
  }
  template <class... Arguments>
  constexpr void emplace_at_(size_t at, Arguments &&...arguments) {
    if (at == size_) {
      return add_(static_cast<Arguments &&>(arguments)...);
    }
    if constexpr (is_ring) {
      if (at == 0 && !__builtin_is_constant_evaluated()) {
        this->me().emplace_front(static_cast<Arguments &&>(arguments)...);
        return;
      }
    }
    T made = make<T>(static_cast<Arguments &&>(
        arguments)...); // before the others move, as it may be made from one
    open_(at, 1);
    element_(at) = static_cast<T &&>(made);
  }
  /// Puts elements in front of another one, and gives the first new one.
  constexpr iterator insert(const_iterator where, size_t count,
                            const T &value) {
    const size_t at = number_of_(where);
    if constexpr (at_once) {
      const T kept = value; // it may be one of the elements that move
      open_(at, count);
      fill_with_(at, count, kept);
      return iterator_at_(at);
    } else {
      const size_t before = size_;
      append_(count, value);
      return settle_(at, before);
    }
  }
  template <class It, class = only_iterators<It>>
  constexpr iterator insert(const_iterator where, It from, It upto) {
    const size_t at = number_of_(where);
    if constexpr (at_once && can_jump<It>) {
      const auto many = static_cast<size_t>(upto - from);
      open_(at, many);
      fill_(at, from, many);
      return iterator_at_(at);
    } else {
      const size_t before = size_;
      append_(from, upto);
      return settle_(at, before);
    }
  }
  template <class Range>
  constexpr iterator insert_range(const_iterator where, Range &&range) {
    const size_t at = number_of_(where);
    const size_t before = size_;
    this->append_range_(static_cast<Range &&>(range));
    return settle_(at, before);
  }
  constexpr iterator erase(const_iterator from, const_iterator upto) {
    const size_t at = number_of_(from);
    const auto many = static_cast<size_t>(upto - from);
    const bool are_here = many <= size_ - at;
    CTC_REQUIRE(are_here, "ctc: these are no elements of the container");
    if constexpr (is_ring) {
      if (!__builtin_is_constant_evaluated() && at < size_ - at - many) {
        shift_(many, 0, at);
        cut_front_(many);
        return iterator_at_(at);
      }
    }
    shift_(at, at + many, size_ - at - many);
    cut_(size_ - many);
    return iterator_at_(at);
  }
  template <class Condition> constexpr void erase_those_(Condition &condition) {
    size_t kept = 0;
    while (kept < size_ && !condition(element_(kept))) {
      ++kept;
    }
    if (kept == size_) {
      return;
    }
    for (size_t next = kept + 1; next < size_; ++next) {
      if (!condition(element_(next))) {
        element_(kept++) = static_cast<T &&>(element_(next));
      }
    }
    cut_(kept);
  }

  /// A ring is compared piece by piece, where bytes are enough.
  template <class Other> constexpr bool same_as_(const Other &other) const {
    if constexpr (!is_ring || !compares_as_bytes<T>) {
      return equal(*this, other);
    } else {
      size_t left = size_;
      bool same = size_ == other.size_;
      while (same && left > 0) {
        const size_t a = place_(size_ - left);
        const size_t b = other.place_(size_ - left);
        const size_t piece =
            smaller_of(left, smaller_of(room - a, Other::room - b));
        same = same_bytes(places_.items + a, other.places_.items + b, piece);
        left -= piece;
      }
      return same;
    }
  }

  /// Copies or moves the elements of another one into this one, which is empty.
  constexpr void take_(const row &other) {
    append_(other.begin(), other.end());
  }
  constexpr void take_(row &&other) {
    for (T &element : other) {
      add_(static_cast<T &&>(element));
    }
    other.clear();
  }

  static constexpr size_t wrapped_(size_t place) noexcept {
    return is_ring && CTC_GUESSED(place >= room) ? place - room : place;
  }
  constexpr size_t place_(size_t index) const noexcept {
    return wrapped_(this->first_ + index);
  }
  constexpr size_t index_(size_t place) const noexcept {
    return wrapped_(place - this->first_);
  }
  constexpr T &element_(size_t index) noexcept {
    return places_.items[is_ring ? place_(index) : index];
  }
  constexpr const T &element_(size_t index) const noexcept {
    return places_.items[is_ring ? place_(index) : index];
  }
  constexpr size_t number_of_(const_iterator where) const {
    return static_cast<size_t>(where - begin());
  }
  constexpr iterator iterator_at_(size_t index) {
    return begin() + static_cast<ptrdiff_t>(index);
  }

  /// Makes an element behind the last one. This is what programs do most while
  /// compiling, and so the usual case is written out: every call would take
  /// more steps than the work itself.
  template <class... Arguments> constexpr void add_(Arguments &&...arguments) {
    CTC_REQUIRE(size_ < N, "ctc: the container is full");
    if constexpr (!is_ring && always_filled<T> &&
                  is_new_value<T, Arguments...>) {
      ((places_.items[size_++] = static_cast<Arguments &&>(arguments)), ...);
      if constexpr (Shape == shape::text) {
        places_.items[size_] = T{};
      }
    } else {
      put(places_.items, place_(size_),
          static_cast<Arguments &&>(arguments)...);
      end_at_(size_ + 1);
    }
  }
  /// Adds elements that are all made from the same arguments. While compiling,
  /// places that aren't used are T{} already.
  template <class... Arguments>
  constexpr void append_(size_t count, const Arguments &...arguments) {
    CTC_REQUIRE(count <= N - size_, "ctc: more elements than the capacity");
    if constexpr (at_once) {
      if constexpr (spare_of<T> != spare::value || sizeof...(Arguments) > 0) {
        fill_with_(size_, count, make<T>(arguments...));
      } else if (!__builtin_is_constant_evaluated()) {
        fill_with_(size_, count, T{});
      }
      end_at_(size_ + count);
    } else {
      for (; count > 0; --count) {
        add_(arguments...);
      }
    }
  }
  template <class It, class = only_iterators<It>>
  constexpr void append_(It from, It upto) {
    if constexpr (at_once && can_jump<It>) {
      append_some_(from, static_cast<size_t>(upto - from));
    } else {
      for (; from != upto; ++from) {
        add_(*from);
      }
    }
  }
  template <class It> constexpr void append_some_(It from, size_t many) {
    CTC_REQUIRE(many <= N - size_, "ctc: more elements than the capacity");
    if constexpr (is_ring) {
      fill_(size_, from, many);
    } else {
      copy_to(places_.items, size_, from, many);
    }
    end_at_(size_ + many);
  }
  constexpr void fill_with_(size_t at, size_t many, const T &value) {
    const size_t place = place_(at);
    const size_t here = is_ring ? smaller_of(many, room - place) : many;
    fill(places_.items, place, here, value);
    if constexpr (is_ring) {
      fill(places_.items, 0, many - here, value);
    }
  }
  /// Copies elements to places that aren't used.
  template <class It> constexpr void fill_(size_t at, It from, size_t many) {
    const size_t place = place_(at);
    if constexpr (is_ring) {
      if (many > room - place) {
        const size_t here = room - place;
        copy_to(places_.items, place, from, here);
        return copy_to(places_.items, 0, from + static_cast<ptrdiff_t>(here),
                       many - here);
      }
    }
    copy_to(places_.items, place, from, many);
  }
  /// Moves the elements behind a former end to the place where they belong.
  constexpr iterator settle_(size_t at, size_t former_size) {
    rotate(*this, at, former_size, size_);
    return iterator_at_(at);
  }
  /// Moves elements to other places of the row.
  constexpr void shift_(size_t to, size_t from, size_t many) {
    if constexpr (is_ring) {
      shift_pieces_(to, from, many);
    } else {
      slide(places_.items, to, from, many);
    }
  }
  /// The same in a ring, where that may be up to three pieces.
  constexpr void shift_pieces_(size_t to, size_t from, size_t many) {
    const bool down = to < from;
    while (many > 0) {
      const size_t last = down ? 0 : many - 1;
      const size_t target = place_(to + last);
      const size_t source = place_(from + last);
      const size_t in_reach = down ? room - larger_of(target, source)
                                   : smaller_of(target, source) + 1;
      const size_t piece = smaller_of(many, in_reach);
      slide(places_.items, down ? target : target + 1 - piece,
            down ? source : source + 1 - piece, piece);
      many -= piece;
      if (down) {
        to += piece;
        from += piece;
      }
    }
  }
  /// Makes room in front of an element. What is in there then isn't needed any
  /// more. Elements that have to be destroyed only make room for one.
  constexpr void open_(size_t at, size_t many) {
    CTC_REQUIRE(many <= N - size_, "ctc: the container is full");
    if constexpr (is_ring) {
      if (!__builtin_is_constant_evaluated() && at < size_ - at) {
        return open_front_(at, many);
      }
    }
    if constexpr (at_once) {
      shift_(at + many, at, size_ - at);
      end_at_(size_ + many);
    } else {
      emplace_back(static_cast<T &&>(element_(size_ - 1)));
      shift_(at + 1, at, size_ - at - 2);
    }
  }
  constexpr void open_front_(size_t at, size_t many) {
    if constexpr (at_once) {
      this->first_ = wrapped_(this->first_ + room - many);
      size_ += many;
      shift_(0, many, at);
    } else {
      this->me().emplace_front(static_cast<T &&>(element_(0)));
      shift_(1, 2, at - 1);
    }
  }
  /// The row gets longer.
  constexpr void end_at_(size_t size) noexcept {
    size_ = size;
    if constexpr (Shape == shape::text) {
      places_.items[size] = T{};
    }
  }
  /// The row gets shorter.
  constexpr void cut_(size_t size) noexcept {
    vacate_(size, size_);
    end_at_(size);
    if constexpr (is_ring) {
      if (__builtin_is_constant_evaluated() && size == 0) {
        this->first_ = 0;
      }
    }
  }
  constexpr void cut_front_(size_t many) noexcept {
    vacate_(0, many);
    this->first_ = place_(many);
    size_ -= many;
    if (__builtin_is_constant_evaluated() && size_ == 0) {
      this->first_ = 0;
    }
  }
  constexpr void vacate_(size_t from, size_t upto) noexcept {
    if constexpr (!is_ring) {
      vacate(places_.items, from, upto);
    } else {
      for (; from < upto; ++from) {
        vacate(places_.items, place_(from), place_(from) + 1);
      }
    }
  }
};

} // namespace ctc::detail

#endif
