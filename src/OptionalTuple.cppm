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

export module MetaUtils26:OptionalTuple;

import std;

export namespace MetaUtils26 {

// Deliberately undefined: a step must return a std::optional.
template <typename T>
struct OptionalTraits;

template <typename T>
struct OptionalTraits<std::optional<T>> {
  using value_type = T;
};

template <typename F>
concept CallableReturnsOptional = std::invocable<F> && requires {
  typename OptionalTraits<
      std::remove_cvref_t<std::invoke_result_t<F>>>::value_type;
};

template <typename... Ts>
class OptionalTupleT : public std::optional<std::tuple<Ts...>> {
  using Base = std::optional<std::tuple<Ts...>>;

 public:
  using Base::Base;

  template <typename F>
    requires CallableReturnsOptional<F>
  auto Append(F&& f) && {
    return std::move(*this).template Extend<false>(std::forward<F>(f));
  }

  // As Append, but the new value goes to the front. Steps still run in the
  // order written.
  template <typename F>
    requires CallableReturnsOptional<F>
  auto Prepend(F&& f) && {
    return std::move(*this).template Extend<true>(std::forward<F>(f));
  }

 private:
  template <bool AtFront, typename F>
  auto Extend(F&& f) && {
    using R = std::remove_cvref_t<std::invoke_result_t<F>>;
    using T = typename OptionalTraits<R>::value_type;
    using Result = std::conditional_t<AtFront, OptionalTupleT<T, Ts...>,
                                      OptionalTupleT<Ts..., T>>;

    // Previous operation failed.
    if (!*this) {
      return Result(std::nullopt);
    }

    // Invoke the next operation.
    auto next = std::invoke(std::forward<F>(f));

    // Next operation failed.
    if (!next) {
      return Result(std::nullopt);
    }

    // Add the new value.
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
};

template <typename F>
  requires CallableReturnsOptional<F>
auto OptionalTuple(F&& f) {
  using R = std::remove_cvref_t<std::invoke_result_t<F>>;
  using T = typename OptionalTraits<R>::value_type;

  using Result = OptionalTupleT<T>;

  auto result = std::invoke(std::forward<F>(f));

  if (!result) {
    return Result(std::nullopt);
  }

  return Result(std::tuple<T>{std::move(*result)});
}

}  // namespace MetaUtils26
