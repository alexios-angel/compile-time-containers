#ifndef CTC_CFUNCTION_HPP
#define CTC_CFUNCTION_HPP

#include "base.hpp"

namespace ctc {

CTC_EXPORT template <class Signature> class cfunction;

namespace detail {

template <class R, class... Arguments> struct callable {
  callable() = default;
  callable(const callable &) = delete;
  callable &operator=(const callable &) = delete;
  CTC_CONSTEXPR_20 virtual R call(Arguments &&...arguments) = 0;
  CTC_CONSTEXPR_20 virtual void
  copy_to(cfunction<R(Arguments...)> &other) const = 0;
  CTC_CONSTEXPR_20 virtual void
  move_to(cfunction<R(Arguments...)> &other) noexcept = 0;
  /// GCC 10 can't delete anything by its virtual destructor while compiling, so
  /// each function deletes itself.
  CTC_CONSTEXPR_20 virtual void end(bool is_elsewhere) noexcept = 0;

protected:
  ~callable() = default;
};

/// What a call gives, if a function can be called with these arguments and
/// gives something that becomes an R.
template <class R, class F, class... Arguments>
auto called_with(int)
    -> decltype(accepts<R>(some<F &>()(some<Arguments>()...)));
template <class R, class F, class... Arguments> void called_with(long);
template <class R> struct result_of {
  template <class F, class... Arguments>
  static constexpr bool fits =
      is_same<decltype(called_with<R, F, Arguments...>(0)), bool>;
};
template <class F, class... Arguments>
auto called(int)
    -> decltype(static_cast<void>(some<F &>()(some<Arguments>()...)), true);
template <class F, class... Arguments> void called(long);
template <> struct result_of<void> {
  template <class F, class... Arguments>
  static constexpr bool fits =
      is_same<decltype(called<F, Arguments...>(0)), bool>;
};

template <class Member> struct signature_of;
template <class C, class R, class... Arguments>
struct signature_of<R (C::*)(Arguments...)> {
  using type = R(Arguments...);
};
template <class C, class R, class... Arguments>
struct signature_of<R (C::*)(Arguments...) const> {
  using type = R(Arguments...);
};
template <class C, class R, class... Arguments>
struct signature_of<R (C::*)(Arguments...) noexcept> {
  using type = R(Arguments...);
};
template <class C, class R, class... Arguments>
struct signature_of<R (C::*)(Arguments...) const noexcept> {
  using type = R(Arguments...);
};

} // namespace detail

/// std::function that also works while compiling, since C++20. There it takes
/// memory from the compiler, and at run time only if the function is larger
/// than three pointers.
template <class R, class... Arguments> class cfunction<R(Arguments...)> {
  using callable = detail::callable<R, Arguments...>;
  template <class F>
  using only_functions =
      detail::when<!detail::is_same<detail::bare<F>, cfunction> &&
                   detail::result_of<R>::template fits<F, Arguments...>>;

public:
  using result_type = R;

  constexpr cfunction() noexcept : none_() {}
  constexpr cfunction(decltype(nullptr)) noexcept : none_() {}
  template <class F, class = only_functions<F>>
  CTC_CONSTEXPR_20 cfunction(F function) : none_() {
    if constexpr (detail::is_pointer<F>) {
      if (function == nullptr) {
        return;
      }
    }
    hold(static_cast<F &&>(function));
  }
  CTC_CONSTEXPR_20 cfunction(const cfunction &other) : none_() {
    if (other.function_ != nullptr) {
      other.function_->copy_to(*this);
    }
  }
  CTC_CONSTEXPR_20 cfunction(cfunction &&other) noexcept : none_() {
    take(other);
  }
  CTC_CONSTEXPR_20 cfunction &operator=(const cfunction &other) {
    if (this != &other) {
      *this = cfunction(other);
    }
    return *this;
  }
  CTC_CONSTEXPR_20 cfunction &operator=(cfunction &&other) noexcept {
    if (this != &other) {
      let_go();
      take(other);
    }
    return *this;
  }
  CTC_CONSTEXPR_20 ~cfunction() { let_go(); }

  CTC_CONSTEXPR_20 void swap(cfunction &other) noexcept {
    detail::exchange(*this, other);
  }
  friend CTC_CONSTEXPR_20 void swap(cfunction &a, cfunction &b) noexcept {
    a.swap(b);
  }
  constexpr explicit operator bool() const noexcept {
    return function_ != nullptr;
  }
  CTC_CONSTEXPR_20 R operator()(Arguments... arguments) const {
    CTC_REQUIRE(function_ != nullptr, "ctc: there is no function to call");
    return function_->call(static_cast<Arguments &&>(arguments)...);
  }
  friend constexpr bool operator==(const cfunction &a,
                                   decltype(nullptr)) noexcept {
    return !a;
  }
  friend constexpr bool operator!=(const cfunction &a,
                                   decltype(nullptr)) noexcept {
    return static_cast<bool>(a);
  }
#if CTC_STANDARD <= 201703L
  friend constexpr bool operator==(decltype(nullptr),
                                   const cfunction &a) noexcept {
    return !a;
  }
  friend constexpr bool operator!=(decltype(nullptr),
                                   const cfunction &a) noexcept {
    return static_cast<bool>(a);
  }
#endif

private:
  template <class F> struct holder final : callable {
    F function;
    CTC_CONSTEXPR_20 explicit holder(F &&from)
        : function(static_cast<F &&>(from)) {}
    CTC_CONSTEXPR_20 explicit holder(const F &from) : function(from) {}
    /// While compiling, MSVC takes `this` in a virtual function for the
    /// callable alone, which has no function. A cast from there finds the whole
    /// holder. GCC 10 can only do that if it has seen the way down, so both
    /// casts are here.
    static constexpr holder &whole(holder &self) noexcept {
      return static_cast<holder &>(static_cast<callable &>(self));
    }
    static constexpr const holder &whole(const holder &self) noexcept {
      return static_cast<const holder &>(static_cast<const callable &>(self));
    }
    CTC_CONSTEXPR_20 R call(Arguments &&...arguments) override {
      F &f = whole(*this).function;
      if constexpr (detail::is_same<R, void>) {
        static_cast<void>(f(static_cast<Arguments &&>(arguments)...));
      } else {
        return f(static_cast<Arguments &&>(arguments)...);
      }
    }
    CTC_CONSTEXPR_20 void copy_to(cfunction &other) const override {
      F copy(whole(*this).function); // a cast to F may stay an lvalue in MSVC
      other.hold(static_cast<F &&>(copy));
    }
    CTC_CONSTEXPR_20 void move_to(cfunction &other) noexcept override {
      other.hold(static_cast<F &&>(whole(*this).function));
    }
    CTC_CONSTEXPR_20 void end(bool is_elsewhere) noexcept override {
      if (is_elsewhere) {
        delete this;
      } else {
        this->~holder();
      }
    }
  };

  template <class F> CTC_CONSTEXPR_20 void hold(F &&function) {
    if constexpr (sizeof(holder<F>) <= sizeof(room_) &&
                  alignof(holder<F>) <= alignof(void *) &&
                  noexcept(::new (CTC_AT(room_))
                               F{static_cast<F &&>(function)})) {
      if (!is_compiling()) {
        function_ =
            ::new (CTC_AT(room_)) holder<F>(static_cast<F &&>(function));
        return;
      }
    }
    function_ = new holder<F>(static_cast<F &&>(function));
  }
  static constexpr bool is_compiling() noexcept {
    return __builtin_is_constant_evaluated();
  }
  constexpr bool is_elsewhere() const noexcept {
    return is_compiling() || static_cast<const void *>(function_) !=
                                 static_cast<const void *>(room_);
  }
  CTC_CONSTEXPR_20 void take(cfunction &other) noexcept {
    if (other.function_ == nullptr) {
      return;
    }
    if (other.is_elsewhere()) {
      function_ = other.function_;
      other.function_ = nullptr;
    } else {
      other.function_->move_to(*this);
      other.let_go();
    }
  }
  CTC_CONSTEXPR_20 void let_go() noexcept {
    if (function_ != nullptr) {
      function_->end(is_elsewhere());
      function_ = nullptr;
    }
  }

  callable *function_ = nullptr;
  union {
    char none_;
    void *aligned_; // as alignas would, but MSVC warns of its padding
    unsigned char room_[4 * sizeof(void *)];
  };
};

template <class R, class... Arguments>
cfunction(R (*)(Arguments...)) -> cfunction<R(Arguments...)>;
template <class F>
cfunction(F)
    -> cfunction<typename detail::signature_of<decltype(&F::operator())>::type>;

} // namespace ctc

#endif
