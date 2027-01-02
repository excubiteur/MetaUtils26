// Unit tests for examples/ExpectedTuple.cpp

import MetaUtils26;
import TestSupport;

using namespace MetaUtils26;
using namespace boost::ut;
using TestSupport::ExpectType;

namespace {

std::expected<int, std::string> init_a() { return 10; }
std::expected<double, std::string> init_b() { return 20.5; }
std::expected<std::string, std::string> init_c() { return "hello"; }
std::expected<bool, std::string> init_d() { return true; }
std::expected<char, std::string> init_e() { return 'X'; }

suite<"ExpectedTuple"> expectedTupleSuite = [] {
  "collects every value in order"_test = [] {
    auto result =
        ExpectedTuple(init_a).Append(init_b).Append(init_c).Append(init_d)
            .Append(init_e);

    ExpectType<decltype(result)::value_type,
               std::tuple<int, double, std::string, bool, char>>();
    ExpectType<decltype(result)::error_type, std::string>();

    expect(fatal(result.has_value()));
    const auto& [a, b, c, d, e] = *result;
    expect(eq(a, 10));
    expect(b == 20.5_d);
    expect(eq(c, std::string{"hello"}));
    expect(d);
    expect(eq(e, 'X'));
  };

  "evaluates left to right"_test = [] {
    std::vector<int> calls;
    auto step = [&calls](int id) {
      return [&calls, id] -> std::expected<int, std::string> {
        calls.push_back(id);
        return id;
      };
    };

    auto result = ExpectedTuple(step(1)).Append(step(2)).Append(step(3));

    expect(result.has_value());
    expect(calls == std::vector{1, 2, 3});
  };

  "keeps the first error and skips the remaining steps"_test = [] {
    int laterCalls = 0;
    auto fail = [] -> std::expected<int, std::string> {
      return std::unexpected("first");
    };
    auto later = [&laterCalls] -> std::expected<int, std::string> {
      ++laterCalls;
      return std::unexpected("second");
    };

    auto result = ExpectedTuple(init_a).Append(fail).Append(later);

    expect(fatal(not result.has_value()));
    expect(eq(result.error(), std::string{"first"}));
    expect(eq(laterCalls, 0));
  };

  "supports move-only values and errors"_test = [] {
    using Ptr = std::unique_ptr<int>;
    auto ok = [] -> std::expected<Ptr, Ptr> { return std::make_unique<int>(1); };
    auto bad = [] -> std::expected<Ptr, Ptr> {
      return std::unexpected(std::make_unique<int>(2));
    };

    auto good = ExpectedTuple(ok).Append(ok);
    expect(fatal(good.has_value()));
    expect(*std::get<1>(*good) == 1);

    auto failed = ExpectedTuple(ok).Append(bad);
    expect(fatal(not failed.has_value()));
    expect(*failed.error() == 2);
  };

  "Prepend puts the new value in front"_test = [] {
    auto one = [] -> std::expected<int, std::string> { return 1; };
    auto two = [] -> std::expected<char, std::string> { return 'b'; };
    auto bad = [] -> std::expected<int, std::string> {
      return std::unexpected("no");
    };

    auto good = ExpectedTuple(one).Prepend(two);
    expect(fatal(good.has_value()));
    expect(*good == std::tuple{'b', 1});

    auto failed = ExpectedTuple(one).Prepend(bad);
    expect(fatal(not failed.has_value()));
    expect(failed.error() == "no");
  };

  "a void step adds no element"_test = [] {
    auto check = [] -> std::expected<void, std::string> { return {}; };

    auto result = ExpectedTuple(check).Append(init_a);

    ExpectType<decltype(result)::value_type, std::tuple<int>>();
    expect(fatal(result.has_value()));
    expect(eq(std::get<0>(*result), 10));
  };
};

}  // namespace

int main() {}
