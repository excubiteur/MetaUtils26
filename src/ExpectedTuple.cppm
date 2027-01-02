/*
 * Copyright © 2026 Frederick Koh
 *
 * This software is released into the public domain under The Unlicense.
 * You are free to use, modify, distribute, sublicense, and sell this software
 * for any purpose, commercial or non-commercial, without restriction.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 *
 * See https://unlicense.org/ for the full license text.
 */

export module MetaUtils26:ExpectedTuple;

import std;

export namespace MetaUtils26 {

// ============================================================
// ExpectedTuple
// ============================================================

template <typename U>
struct ExpectedTraits;

template <typename T, typename E>
struct ExpectedTraits<std::expected<T, E>> {
  using value_type = T;
  using error_type = E;
};

template <typename F, typename E>
concept ExpectedStep =
    std::invocable<F> &&
    std::same_as<typename ExpectedTraits<std::remove_cvref_t<
                     std::invoke_result_t<F>>>::error_type,
                 E>;

template <typename E, typename... Ts>
class ExpectedTupleT : public std::expected<std::tuple<Ts...>, E> {
  using Base = std::expected<std::tuple<Ts...>, E>;

 public:
  using Base::Base;

  // A step returning std::expected<void, E> is evaluated and checked for an
  // error, but adds nothing.
  template <typename F>
    requires ExpectedStep<F, E>
  auto Append(F&& f) && {
    return std::move(*this).template Extend<false>(std::forward<F>(f));
  }

  // As Append, but the new value goes to the front. Steps still run in the
  // order written.
  template <typename F>
    requires ExpectedStep<F, E>
  auto Prepend(F&& f) && {
    return std::move(*this).template Extend<true>(std::forward<F>(f));
  }

 private:
  template <bool AtFront, typename F>
  auto Extend(F&& f) && {
    using R = std::remove_cvref_t<std::invoke_result_t<F>>;
    using T = typename ExpectedTraits<R>::value_type;

    if constexpr (std::is_void_v<T>) {
      // Previous operation failed: keep its error.
      if (*this) {
        // Invoke the next operation.
        auto next = std::invoke(std::forward<F>(f));
        if (!next) {
          return ExpectedTupleT(std::unexpected(std::move(next).error()));
        }
      }
      return ExpectedTupleT(std::move(*this));
    } else {
      using Result =
          std::conditional_t<AtFront, ExpectedTupleT<E, T, Ts...>,
                             ExpectedTupleT<E, Ts..., T>>;

      // Previous operation failed: propagate the error.
      if (!*this) {
        return Result(std::unexpected(std::move(*this).error()));
      }

      // Invoke the next operation.
      auto next = std::invoke(std::forward<F>(f));

      // Next operation failed.
      if (!next) {
        return Result(std::unexpected(std::move(next).error()));
      }

      // Both succeeded: add the new value.
      // Construct the new tuple in place: one move per element.
      // (operator*, unlike value(), also allows a move-only E.)
      return std::apply(
          [&]<typename... Us>(Us&&... values) {
            if constexpr (AtFront) {
              return Result(std::in_place, std::move(*next),
                            std::forward<Us>(values)...);
            } else {
              return Result(std::in_place, std::forward<Us>(values)...,
                            std::move(*next));
            }
          },
          std::move(**this));
    }
  }
};

template <typename F>
  requires std::invocable<F> && requires {
    typename ExpectedTraits<
        std::remove_cvref_t<std::invoke_result_t<F>>>::value_type;
  }
auto ExpectedTuple(F&& f) {
  using R = std::remove_cvref_t<std::invoke_result_t<F>>;
  using E = typename ExpectedTraits<R>::error_type;

  // Start empty; Append decides whether the first step contributes a value.
  return ExpectedTupleT<E>(std::tuple<>{}).Append(std::forward<F>(f));
}

}  // namespace MetaUtils26
