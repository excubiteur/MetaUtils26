module;

// Boost.Mp11 has no module, so this global module fragment is the one place in
// the tests that needs an #include. TypeList.cppm does the same.
#include <boost/mp11.hpp>

export module TestSupport;

export import std;
export import boost.ut;

export namespace TestSupport {

// The Mp11 names that appear in TypeList's interface.
namespace mp11 {
using boost::mp11::mp_false;
using boost::mp11::mp_identity;
using boost::mp11::mp_list;
using boost::mp11::mp_size_t;
}  // namespace mp11

// Type equality as a test assertion: a mismatch fails the running test and
// names both types, instead of stopping the build as static_assert would.
template <typename Actual, typename Expected>
void ExpectType(const boost::ut::reflection::source_location& where =
                    boost::ut::reflection::source_location::current()) {
  static constexpr auto actual = std::meta::dealias(^^Actual);
  static constexpr auto expected = std::meta::dealias(^^Expected);
  static constexpr bool same = actual == expected;
  static constexpr auto actualName =
      std::define_static_string(std::meta::display_string_of(actual));
  static constexpr auto expectedName =
      std::define_static_string(std::meta::display_string_of(expected));

  boost::ut::expect(same, where) << "type mismatch, actual:" << actualName
                                 << "expected:" << expectedName << "\n";
}

}  // namespace TestSupport
