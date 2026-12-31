// Unit tests for the helpers that have no example program: FixedString,
// Specializes, MemberPointerTraits and FindGlobalFunction.

import MetaUtils26;
import TestSupport;

using namespace MetaUtils26;
using namespace boost::ut;
using TestSupport::ExpectType;

// FindGlobalFunction searches the global namespace, so these live there.
int metautils_probe_answer() { return 42; }

namespace {

template <FixedString Name>
struct Tag {
  static constexpr std::string_view name = Name;
  static constexpr const char* c_str = Name;
};

struct Player {
  int health;
  int heal(int amount) { return health += amount; }
};

template <typename T>
using Vector = std::vector<T>;

suite<"FixedString"> fixedStringSuite = [] {
  "carries a literal as a template argument"_test = [] {
    expect(eq(Tag<"health">::name, std::string_view{"health"}));
    expect(eq(std::string_view{Tag<"health">::c_str},
              std::string_view{"health"}));
  };

  "excludes the terminator from the string_view"_test = [] {
    static constexpr FixedString empty{""};
    static constexpr FixedString abc{"abc"};

    expect(eq(std::string_view{empty}.size(), 0uz));
    expect(eq(std::string_view{abc}.size(), 3uz));
  };

  "equal literals name the same specialisation"_test = [] {
    ExpectType<Tag<"a">, Tag<"a">>();
    expect(not std::same_as<Tag<"a">, Tag<"b">>);
  };
};

suite<"Specializes"> specializesSuite = [] {
  "matches type and non-type template arguments"_test = [] {
    expect(Specializes(^^std::vector<int>, ^^std::vector));
    expect(Specializes(^^std::array<int, 3>, ^^std::array));
  };

  "sees through aliases"_test = [] {
    expect(Specializes(^^Vector<int>, ^^std::vector));
  };

  "rejects other templates and non-templates"_test = [] {
    expect(not Specializes(^^std::vector<int>, ^^std::array));
    expect(not Specializes(^^int, ^^std::vector));
  };
};

suite<"MemberPointerTraits"> memberPointerTraitsSuite = [] {
  "splits a data member pointer"_test = [] {
    using Traits = MemberPointerTraits<decltype(&Player::health)>;

    ExpectType<Traits::class_type, Player>();
    ExpectType<Traits::member_type, int>();
  };

  "splits a member function pointer"_test = [] {
    using Traits = MemberPointerTraits<decltype(&Player::heal)>;

    ExpectType<Traits::class_type, Player>();
    ExpectType<Traits::member_type, int(int)>();
  };
};

suite<"FindGlobalFunction"> findGlobalFunctionSuite = [] {
  "finds a function that can be spliced and called"_test = [] {
    static constexpr auto f = FindGlobalFunction("metautils_probe_answer");
    static constexpr bool found = f != std::meta::info{};

    expect(fatal(found));
    expect(eq([:f:](), 42));
  };

  "matches part of a name"_test = [] {
    static constexpr auto f = FindGlobalFunction("probe_answ");
    static constexpr bool found = f == ^^metautils_probe_answer;

    expect(found);
  };

  "returns a null reflection when nothing matches"_test = [] {
    static constexpr bool null =
        FindGlobalFunction("metautils_no_such_function") == std::meta::info{};

    expect(null);
  };
};

}  // namespace

int main() {}
