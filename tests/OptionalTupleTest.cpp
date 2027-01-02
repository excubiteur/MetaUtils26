// Unit tests for examples/OptionalTuple.cpp

import MetaUtils26;
import TestSupport;

using namespace MetaUtils26;
using namespace boost::ut;
using TestSupport::ExpectType;

namespace {

std::optional<int> init_a() { return 10; }
std::optional<double> init_b() { return 20.5; }
std::optional<std::string> init_c() { return std::nullopt; }

template <typename F>
concept Appendable =
    requires(OptionalTupleT<int> t, F f) { std::move(t).Append(f); };

suite<"OptionalTuple"> optionalTupleSuite = [] {
  "rejects steps that do not return std::optional"_test = [] {
    auto good = [] { return std::optional<int>{1}; };
    auto bad = [] -> std::expected<int, std::string> { return 1; };
    auto plain = [] { return 1; };

    expect(Appendable<decltype(good)>);
    expect(not Appendable<decltype(bad)>);
    expect(not Appendable<decltype(plain)>);
  };

  "Prepend puts the new value in front"_test = [] {
    auto one = [] { return std::optional<int>{1}; };
    auto two = [] { return std::optional<char>{'b'}; };

    auto result = OptionalTuple(one).Prepend(two);
    expect(fatal(result.has_value()));
    expect(*result == std::tuple{'b', 1});
  };

  "is empty when a step is empty"_test = [] {
    auto result = OptionalTuple(init_a).Append(init_b).Append(init_c);

    ExpectType<decltype(result)::value_type,
               std::tuple<int, double, std::string>>();
    expect(not result.has_value());
  };

  "collects every value when all steps succeed"_test = [] {
    auto result = OptionalTuple(init_a).Append(init_b);

    expect(fatal(result.has_value()));
    const auto& [a, b] = *result;
    expect(eq(a, 10));
    expect(b == 20.5_d);
  };

  "evaluates left to right and stops at the first empty step"_test = [] {
    std::vector<int> calls;
    auto step = [&calls](int id, std::optional<int> value) {
      return [&calls, id, value] {
        calls.push_back(id);
        return value;
      };
    };

    auto result = OptionalTuple(step(1, 1))
                      .Append(step(2, std::nullopt))
                      .Append(step(3, 3));

    expect(not result.has_value());
    expect(calls == std::vector{1, 2});
  };
};

}  // namespace

int main() {}
