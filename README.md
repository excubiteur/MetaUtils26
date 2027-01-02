# MetaUtils26

Small C++26 utilities that make two kinds of code easier to read: working with lists of types, and running a series of steps that might fail.

Template metaprogramming usually reads inside out, and each bit of logic needs its own named helper template. Error handling for several initialisations tends to become a ladder of `if` checks. MetaUtils26 addresses both:

```cpp
// Boost.Mp11: read from the inside out
mp_transform<F, mp_filter<P, L>>

// TypeList: read in the order it happens
// (uses boost mp11 inside)
L::Filter<P>::Transform<F>

// Run steps left to right and stop at the first failure
auto result = ExpectedTuple(init_a).Append(init_b).Append(init_c);
```

Everything lives in namespace `MetaUtils26` and comes from a single `import MetaUtils26;`.

| Component | What it does |
|---|---|
| `ExpectedTuple` | Collects the values of several `std::expected` steps into one tuple, or the first error |
| `OptionalTuple` | The same for `std::optional` |
| `TypeList` | A compile-time list of types with chainable operations, built on Boost.Mp11 |
| `FixedString`, `MetaString`, `MetaValue` | Carry strings and values as template arguments and types |
| `Specializes`, `MemberPointerTraits`, `FindGlobalFunction` | Reflection and trait helpers |

## Contents

- [Requirements](#requirements), [Build](#build) and [Use](#use)
- Tutorial
  - [Your first program](#your-first-program)
  - [ExpectedTuple](#expectedtuple)
  - [OptionalTuple](#optionaltuple)
  - [TypeList](#typelist)
  - [Other helpers](#other-helpers)
- [Alternative: `std::vector<std::meta::info>`](#alternative-stdvectorstdmetainfo)

## Requirements

GCC 16.2 (`-freflection`, `import std`), CMake 4.5+, Ninja, Conan 2.
Boost 1.91 (Mp11), fetched by Conan.

## Build

```sh
conan profile detect --exist-ok
conan create . -pr conan/profiles/gcc16 --build=missing   # package, run examples and test_package
conan build  . -pr conan/profiles/gcc16 --build=missing   # work inside this repo
```

Add `-c tools.build:skip_test=True` to leave the examples and unit tests out.
The unit tests in [`tests/`](tests) cover the examples and helpers. They use
[Boost.UT](https://github.com/boost-ext/ut), which CMake fetches from GitHub.
Edit the compiler paths in `conan/profiles/gcc16` if GCC is not in `/opt/gcc-16.2.0`.

## Use

```python
self.requires("metautils26/0.1.0")
```

```cmake
set(CMAKE_CXX_MODULE_STD ON)
add_compile_options(-freflection)   # also applies to the std module
find_package(MetaUtils26 CONFIG REQUIRED)
target_link_libraries(app PRIVATE MetaUtils26::MetaUtils26)
```

## Tutorial

### Your first program

Build and install the package once with `conan create` (see [Build](#build)), add the lines from [Use](#use) to your project, and try:

```cpp
import std;
import MetaUtils26;

using namespace MetaUtils26;

std::optional<int> width() { return 640; }
std::optional<int> height() { return 480; }

int main() {
  if (auto size = OptionalTuple(width).Append(height)) {
    auto&& [w, h] = *size;
    std::println("{}x{}", w, h);  // 640x480
  }
}
```

You pass the functions themselves (`width`, not `width()`), so a step runs only if every step before it succeeded.

### ExpectedTuple

Say you need to initialise `a`, `b`, `c`, `d` and `e`, and return early if any of them fails. If each is created by a function returning `std::expected`, chain them ([`examples/ExpectedTuple.cpp`](examples/ExpectedTuple.cpp)):

```cpp
import std;
import MetaUtils26;

std::expected<int, std::string> init_a() { return 10; }

std::expected<double, std::string> init_b() { return 20.5; }

std::expected<std::string, std::string> init_c() { return "hello"; }

std::expected<bool, std::string> init_d() { return true; }

std::expected<char, std::string> init_e() { return 'X'; }

int main() {
  using namespace MetaUtils26;

  int a;
  double b;
  std::string c;
  bool d;
  char e;

  // result is std::expected<std::tuple<...>, std::string>
  auto result =
      ExpectedTuple(init_a).Append(init_b).Append(init_c).Append(init_d).Append(
          init_e);

  if (!result) {
    std::println("error: {}", result.error());
    return 1;  // return early
  }
  std::tie(a, b, c, d, e) = std::move(result).value();
}
```

How it behaves:

- Evaluation is left to right. The first error is kept and the remaining steps are not run.
- The result is a class derived from `std::expected<std::tuple<...>, E>`, so `has_value()`, `value()`, `error()` and `*result` work as usual.
- All steps must use the same error type `E`. If yours differ, convert them with `transform_error` inside each step.
- A step returning `std::expected<void, E>` is checked for an error but adds nothing to the tuple.
- A step is called with no arguments. It can be a function or a lambda, including one that captures.
- `Prepend` takes the same steps as `Append` and runs them in the same order, but puts each value at the front. With libstdc++, which destroys the first element first, a `Prepend` chain releases the newest value first.
- Each `Append` moves the earlier values into a new tuple, so values must be movable, and n steps cost O(n²) moves.
- `and_then`, `transform` and the other monadic operations return a plain `std::expected`, which has no `Append`.
- `Append` and `Prepend` can only be called on an rvalue. If you stored a partial chain in a variable, write `std::move(partial).Append(next)`.

A step that only checks something, followed by one that fails:

```cpp
import std;
import MetaUtils26;

using namespace MetaUtils26;

std::expected<void, std::string> check_network() { return {}; }
std::expected<int, std::string> parse_port() { return 8080; }
std::expected<std::string, std::string> parse_host() {
  return std::unexpected("no host");
}

int main() {
  auto config =
      ExpectedTuple(check_network).Append(parse_port).Append(parse_host);

  // check_network returns void, so it has no slot in the tuple
  static_assert(std::same_as<decltype(config)::value_type,
                             std::tuple<int, std::string>>);

  if (!config) std::println("error: {}", config.error());  // error: no host
}
```

For the functional programmer: for a fixed `E`, write `T A` for `std::expected<A, E>`. `Append` has the shape `T A × (1 → T B) → T (A × B)`, with the tuple kept flat. The second argument is a thunk, so its effects happen only if the first succeeded. This is the product induced by the `expected` monad, not an applicative that accumulates errors. A step receives no arguments, so it cannot use an earlier result.

### OptionalTuple

The same idea for steps returning `std::optional` ([`examples/OptionalTuple.cpp`](examples/OptionalTuple.cpp)). Here the third step is empty, so `result` is empty too:

```cpp
import std;
import MetaUtils26;

std::optional<int> init_a() { return 10; }

std::optional<double> init_b() { return 20.5; }

std::optional<std::string> init_c() { return std::nullopt; }

int main() {
  using namespace MetaUtils26;

  int a;
  double b;
  std::string c;

  // result is std::optional<std::tuple<...>>
  auto result = OptionalTuple(init_a).Append(init_b).Append(init_c);

  if (result) {
    std::tie(a, b, c) = std::move(result).value();
  }
}
```

At the first empty result the remaining steps are skipped. The result derives from `std::optional<std::tuple<...>>`, and `Prepend` is available here too. Both need an rvalue. Every step must return a `std::optional`.

### TypeList

A `TypeList` is a compile-time list of types. Operations on types are member aliases, and operations that run code are static member functions.

Where Mp11 needs a named helper template, you can often write a lambda where it is used:

```cpp
template <typename T> using Pointer = T*;   // declared elsewhere
L::Transform<Pointer>

L::TransformToCallableReturnType<[]<typename T>(MetaIdentity<T>) -> T* { return {}; }>
```

Only the lambda's return type is used. Its body never runs. A function cannot return an array, a function or an abstract class, and top-level `const` is dropped from a returned scalar. To produce such a type, return `MetaIdentity<U>` and then unwrap with `Transform`, using `template <typename T> using Unwrap = typename T::type;`.

The sections below are [`examples/TypeListTutorial.cpp`](examples/TypeListTutorial.cpp), in order. Nearly everything is checked by `static_assert`, so if it compiles, the claims hold. They share this setup:

```cpp
#include <boost/mp11.hpp>

import std;
import MetaUtils26;

using namespace MetaUtils26;
using std::same_as;
```

#### 1. Construction

Make a list directly or from any template of types, and convert it back.

```cpp
using Numbers = TypeList<char, int, long, float, double>;

// The underlying mp11 list, for when you need an mp11 algorithm directly
static_assert(same_as<Numbers::type, boost::mp11::mp_list<char, int, long,
                                                          float, double>>);

// AsTypeList converts any template of types (tuple, variant, mp_list ...)
static_assert(same_as<AsTypeList<std::tuple<int, char>>, TypeList<int, char>>);

// CopyParamsTo goes the other way
static_assert(same_as<TypeList<int, char>::CopyParamsTo<std::variant>,
                      std::variant<int, char>>);

// Append takes a list (any template of types), not individual types
static_assert(same_as<TypeList<int>::Append<TypeList<char, long>>,
                      TypeList<int, char, long>>);
static_assert(same_as<TypeList<int>::Append<std::tuple<char>>,
                      TypeList<int, char>>);

// Unique keeps the first occurrence of each type
static_assert(same_as<TypeList<int, char, int, char>::Unique,
                      TypeList<int, char>>);
```

#### 2. Queries and access

Size, emptiness and element access.

```cpp
// Lower case is a value, upper case is the corresponding mp11 type
static_assert(Numbers::size == 5);
static_assert(!Numbers::empty);
static_assert(same_as<Numbers::Size, boost::mp11::mp_size_t<5>>);
static_assert(same_as<Numbers::Empty, boost::mp11::mp_false>);

static_assert(same_as<Numbers::First, char>);
static_assert(same_as<Numbers::Last, double>);
static_assert(same_as<Numbers::GetItem<2>, long>);  // zero based

// An empty list is valid: First and Last are not members 
static_assert(TypeList<>::empty && TypeList<>::size == 0);
template<typename T>
concept HasFirst = requires { typename T::First; };
static_assert(!HasFirst<TypeList<>>);
static_assert(HasFirst<TypeList<int>>); 
template<typename T>
concept HasLast = requires { typename T::Last; };
static_assert(!HasLast<TypeList<>>);
static_assert(HasLast<TypeList<int>>);
```

#### 3. Predicates

Ask whether all or any elements satisfy a condition. Lambdas take a `MetaIdentity<T>`, so they see the exact element type.

```cpp
// An existing trait can be passed by name
static_assert(Numbers::AllOf<std::is_arithmetic>::value);
static_assert(Numbers::AnyOf<std::is_floating_point>::value);

// Anything else is written inline. Return a type with ::value; MetaBool
// turns any constant expression into one. (A plain bool does not work.)
static_assert(Numbers::AnyOfUsingPredicateReturningMetaBool<
              []<typename T>(MetaIdentity<T>) {
                return MetaBool<(sizeof(T) <= 2)>{};
              }>::value);

static_assert(Numbers::AllOfUsingPredicateReturningMetaBool<
              []<typename T>(MetaIdentity<T>) {
                return MetaBool<std::is_signed_v<T> ||
                                          std::is_floating_point_v<T>>{};
              }>::value);

// On an empty list, "all" is true and "any" is false
static_assert(TypeList<>::AllOf<std::is_integral>::value);
static_assert(!TypeList<>::AnyOf<std::is_integral>::value);

// The argument is a MetaIdentity<T> (boost::mp11::mp_identity), so T is exactly
// the element type: qualifiers and references survive, and elements that cannot
// be passed by value (void, abstract classes) work too.
static_assert(TypeList<const int>::AnyOfUsingPredicateReturningMetaBool<
              []<typename T>(MetaIdentity<T>) {
                return MetaBool<std::is_const_v<T>>{};
              }>::value);
static_assert(TypeList<const int>::AnyOf<std::is_const>::value);
```

#### 4. Filtering

Keep only the elements that match.

```cpp
static_assert(same_as<Numbers::Filter<std::is_floating_point>,
                      TypeList<float, double>>);

static_assert(same_as<Numbers::FilterWithCallableReturningMetaBool<
                          []<typename T>(MetaIdentity<T>) {
                            return MetaBool<(sizeof(T) == 4)>{};
                          }>,
                      TypeList<int, float>>);
```

#### 5. Transforming

Map each element to a new type, flatten nested lists, or map to zero or more types.

```cpp
// A unary alias or trait by name. The result is the specialisation itself, so
// pass the _t alias to get a trait's ::type.
static_assert(same_as<TypeList<int, char>::Transform<std::add_pointer_t>,
                      TypeList<int*, char*>>);

// Inline: a trailing return type states the mapping directly
static_assert(same_as<TypeList<int, char>::TransformToCallableReturnType<
                          []<typename T>(MetaIdentity<T>) -> const T* { return {}; }>,
                      TypeList<const int*, const char*>>);

// If the result type has no default value, no return statement is needed
static_assert(same_as<TypeList<int>::TransformToCallableReturnType<
                          []<typename T>(MetaIdentity<T>) -> std::reference_wrapper<T> {
                            std::unreachable();
                          }>,
                      TypeList<std::reference_wrapper<int>>>);

// Branching needs no partial specialisations, only if constexpr
static_assert(same_as<TypeList<char, float>::TransformToCallableReturnType<
                          []<typename T>(MetaIdentity<T>) {
                            if constexpr (std::is_integral_v<T>)
                              return 0LL;
                            else
                              return 0.0L;
                          }>,
                      TypeList<long long, long double>>);

// Join splices in elements that are themselves TypeLists. One level only, and
// other list templates are left alone.
using Nested = TypeList<int, TypeList<char, TypeList<long>>, std::tuple<float>>;
static_assert(same_as<Nested::Join, TypeList<int, char, TypeList<long>,
                                             std::tuple<float>>>);

// TransformMany = Transform then Join: each element maps to zero or more.
// Returning TypeList<> drops the element, so this filters and maps in one step.
// The naming was borrowed from .NET (Select/SelectMany).
// When the function returns a TypeList, this is monadic bind (Transform being fmap).
// A result that is not a TypeList is not rejected: it passes through unchanged.
static_assert(same_as<TypeList<int, float, char>::
                          TransformManyToCallableReturnType<
                              []<typename T>(MetaIdentity<T>) {
                                if constexpr (std::is_integral_v<T>)
                                  return TypeList<T, T*>{};
                                else
                                  return TypeList<>{};
                              }>,
                      TypeList<int, int*, char, char*>>);

// The by-name version takes a unary template returning a TypeList
template <typename T>
using WithPointer = TypeList<T, T*>;

static_assert(same_as<TypeList<int>::TransformMany<WithPointer>,
                      TypeList<int, int*>>);

// Operations chain
static_assert(same_as<Numbers::Filter<std::is_integral>
                          ::Transform<std::make_unsigned_t>
                          ::Append<TypeList<bool>>,
                      TypeList<unsigned char, unsigned, unsigned long, bool>>);
```

#### 6. Folding values out

Turn a list of types into a `constexpr` array of values.

```cpp
// mp11 lists hold types, not values, so values are wrapped in types:
//     MetaValue<42>::value      is 42
//     MetaString<"abc">::value  is std::string_view "abc"
static_assert(MetaValue<42>::value == 42);
static_assert(MetaString<"abc">::value == "abc");

// GetValuesFromTypes<Ts...>::cast<T> is a constexpr array of each Ts::value
// converted to T. It pairs with CopyParamsTo to turn a list into an array.
static constexpr auto& sizes =
    TypeList<char, std::int32_t, std::int64_t>
        ::TransformToCallableReturnType<[]<typename T>(MetaIdentity<T>) {
          return MetaValue<sizeof(T)>{};
        }>
        ::CopyParamsTo<GetValuesFromTypes>
        ::cast<std::size_t>;  // const std::size_t[3]

static_assert(std::size(sizes) == 3);
static_assert(sizes[0] == 1 && sizes[1] == 4 && sizes[2] == 8);

// Any type with a static ::value works directly, without MetaValue
static_assert(GetValuesFromTypes<MetaTrue, MetaFalse>
                  ::cast<int>[0] == 1);

// The list must be non-empty: an array cannot be deduced to have zero length.
```

#### 7. Runtime iteration

Run code once for each type.

```cpp
struct Circle {
  static constexpr std::string_view name = "circle";
  int sides = 0;
};
struct Square {
  static constexpr std::string_view name = "square";
  int sides = 4;
};
using Shapes = TypeList<Circle, Square>;

void iteration() {
  // DoForEach passes a value-initialised object of each type, so every element
  // must be default constructible.
  Shapes::DoForEach([](auto shape) {
    std::println("{} has {} sides", shape.name, shape.sides);
  });

  // DoForEachWithIndex passes the index as a type (I::value is constexpr) and
  // the element wrapped in mp_identity. No element is constructed, so this
  // works for void, references and types without default constructors.
  TypeList<void, int&, std::string>::DoForEachWithIndex(
      []<typename I, typename Id>(I, Id) {
        using T = typename Id::type;
        static constexpr std::size_t index = I::value;
        // display_string_of is C++26 reflection, not part of TypeList
        std::println("{}: {}", index, std::meta::display_string_of(std::meta::dealias(^^T)));
      });
}
```

#### 8. Runtime indexing

Turn a runtime index into a compile-time type.

```cpp
// WithRuntimeIndex(i, f) turns a runtime i into a compile-time type: it calls
// f(GetItem<i>{}). Rules:
//   * every instantiation of f must return the SAME type
//   * elements must be default constructible
//   * i must be less than size (a precondition; it is not a checked error)
//   * the list must not be empty (compile error)
std::string_view shapeName(std::size_t i) {
  return Shapes::WithRuntimeIndex(
      i, []<typename S>(S) { return S::name; });
}

void indexing() {
  for (std::size_t i = 0; i < Shapes::size; ++i)
    std::println("shape {} is a {}", i, shapeName(i));

  // When results differ per element, consume them inside the lambda and
  // return void (or a common type)
  TypeList<int, double>::WithRuntimeIndex(1, []<typename T>(T value) {
    std::println("default value: {}", value);
  });
}
```

#### 9. Use in templates

Inside templates you need the `template` and `typename` keywords. This block also contains the tutorial's `main`.

```cpp
// When the list is a template parameter, member templates need `template`, and
// member types need `typename`
template <typename List>
using IntegralPointers = typename List::template Filter<
    std::is_integral>::template Transform<std::add_pointer_t>;

static_assert(same_as<IntegralPointers<Numbers>,
                      TypeList<char*, int*, long*>>);

// An inline lambda can use the enclosing template's parameters. A named
// metafunction would need them passed in through an extra template layer.
template <typename List, std::size_t Limit>
using NoBiggerThan =
    typename List::template FilterWithCallableReturningMetaBool<
        []<typename T>(MetaIdentity<T>) {
          return MetaBool<(sizeof(T) <= Limit)>{};
        }>;

static_assert(same_as<NoBiggerThan<Numbers, 1>, TypeList<char>>);
static_assert(same_as<NoBiggerThan<Numbers, 4>, TypeList<char, int, float>>);

int main() {
  iteration();
  indexing();
}
```

### Other helpers

`FixedString` lets a string literal be a template argument. `Specializes` asks, by reflection, whether a type is a specialisation of a class template, including templates with non-type parameters. `MemberPointerTraits` splits a member pointer type into its class and member types. `FindGlobalFunction` returns a reflection of a global function.

```cpp
import std;
import MetaUtils26;

using namespace MetaUtils26;

template <FixedString Name>
struct Tag {
  static constexpr std::string_view name = Name;
};
static_assert(Tag<"health">::name == "health");

static_assert(Specializes(^^std::vector<int>, ^^std::vector));
static_assert(Specializes(^^std::array<int, 3>, ^^std::array));
static_assert(!Specializes(^^int, ^^std::vector));

struct Player { int health; };
using Traits = MemberPointerTraits<decltype(&Player::health)>;
static_assert(std::same_as<Traits::class_type, Player>);
static_assert(std::same_as<Traits::member_type, int>);

void say_hello() { std::println("hello"); }

int main() {
  constexpr auto f = FindGlobalFunction("say_hello");
  static_assert(f != std::meta::info{});
  [:f:]();  // splice the reflection back into code and call it
}
```

`FindGlobalFunction` matches the exact identifier. An overloaded name is a compile-time error. If nothing matches it returns a null `std::meta::info`.

## Examples

The full programs are in [`examples/`](examples): `ExpectedTuple`, `OptionalTuple` and `TypeListTutorial`.

## Alternative: `std::vector<std::meta::info>`

C++26 lets you treat types as ordinary values. `^^T` is a `std::meta::info` describing `T`, so a list of types can be a `std::vector`, and list operations can be ordinary loops and range algorithms. This section shows what that looks like and when it is preferable to `TypeList`. The snippets are illustrative: they are not part of the build or the tests.

### Getting in and out

```cpp
import std;
import MetaUtils26;

using namespace MetaUtils26;
using Types = std::vector<std::meta::info>;

// The arguments of any specialisation: TypeList, std::tuple, std::variant ...
consteval Types types_of(std::meta::info list) {
  return std::meta::template_arguments_of(std::meta::dealias(list));
}

using Numbers = TypeList<char, int, long, float, double>;
using AsTuple = [:std::meta::substitute(^^std::tuple, types_of(^^Numbers)):];
static_assert(std::same_as<AsTuple, std::tuple<char, int, long, float, double>>);
```

`substitute` builds a specialisation from a template and a range of reflections, and the splice `[: :]` turns the result back into a type. Together they replace `CopyParamsTo`.

### Filter and transform

```cpp
consteval Types unsigned_integrals(Types types) {
  auto out =
      types
      | std::views::filter([](std::meta::info t) {
          return std::meta::is_integral_type(t);
        })
      | std::views::transform([](std::meta::info t) {
          return std::meta::make_unsigned(t);
        })
      | std::ranges::to<std::vector>();
  out.push_back(^^bool);
  return out;
}

using Result = [:std::meta::substitute(
    ^^TypeList, unsigned_integrals(types_of(^^Numbers))):];
static_assert(std::same_as<
              Result, TypeList<unsigned char, unsigned, unsigned long, bool>>);
```

There is no `MetaIdentity` and no `MetaBool`: a predicate returns `bool`, and a transformation returns a reflection. Since a reflection is not a function's return *type*, the result may be an array, a function type, an abstract class or `const int`.

Wrap standard metafunctions in a lambda, as above. Do not pass `&std::meta::is_integral_type`: taking the address of a standard library function is not generally supported.

### Transform-many and unique

```cpp
consteval Types transform_many(const Types& types, auto f) {  // f: info -> Types
  Types out;
  for (auto t : types) out.append_range(f(t));
  return out;
}

consteval Types unique(const Types& types) {
  Types out;
  for (auto t : types) {
    auto d = std::meta::dealias(t);
    if (!std::ranges::contains(out, d)) out.push_back(d);
  }
  return out;
}
```

Here a callable that returns one reflection instead of a list is a compile error, whereas `TypeList::TransformMany` passes a non-list result through.

`unique` is quadratic, because reflections can be compared for equality but have no ordering. The `dealias` matters: a reflection of an alias does not compare equal to a reflection of the type it names.

### Iterating at run time

A `std::vector` built during constant evaluation cannot survive into run time. `std::define_static_array` copies it into static storage, and an expansion statement (`template for`) walks it.

```cpp
struct Circle { static constexpr std::string_view name = "circle"; };
struct Square { static constexpr std::string_view name = "square"; };
using Shapes = TypeList<Circle, Square>;

static constexpr auto shapes = std::define_static_array(types_of(^^Shapes));

void print_all() {
  template for (constexpr auto t : shapes) {
    using S = [:t:];
    std::println("{}", S::name);
  }
}

std::string_view shape_name(std::size_t i) {  // precondition: i < shapes.size()
  std::size_t k = 0;
  template for (constexpr auto t : shapes) {
    using S = [:t:];
    if (i == k++) return S::name;
  }
  std::unreachable();
}
```

`shape_name` is written as a chain of comparisons. An optimiser may turn it into a jump table, but nothing guarantees it. `WithRuntimeIndex` uses Mp11's `mp_with_index`, which is designed for this job.

### Values

```cpp
static constexpr auto sizes = std::define_static_array(
    types_of(^^Numbers)
    | std::views::transform([](std::meta::info t) {
        return std::meta::size_of(t);
      }));
```

This needs no `MetaValue` wrappers, and an empty list is not a special case.

### Correspondence

| `TypeList` | Reflection |
| --- | --- |
| `size`, `GetItem<I>` | `v.size()`, `v[I]` |
| `Filter`, `Transform` | `views::filter`, `views::transform` |
| `Append` | `append_range` |
| `TransformMany` | a loop with `append_range` |
| `AllOf`, `AnyOf` | `ranges::all_of`, `ranges::any_of` |
| `CopyParamsTo` | `substitute` and a splice |
| `DoForEach` | `template for` |

### Limits

- **Compile time only.** `std::meta::info` cannot be used at run time.
- **Function parameters cannot be spliced.** Inside `consteval void f(std::meta::info t)`, `[:t:]` is ill-formed, because `t` is not a constant expression there. Use `substitute`, or make the reflection a template argument.
- **A vector is not a type.** It cannot be deduced from a function argument or matched by a partial specialisation. Where the list is part of an interface, as in `template <typename... Ts> void f(TypeList<Ts...>)`, a type list is still needed.
- **Compile-time cost** has not been measured here. Measure before switching for speed.

### Which to use

Use reflection for *computing* with types: filtering, deduplicating, sorting by a key such as size, or any logic with several steps and local state. Use `TypeList` for *carrying* types through templates and interfaces, and for short chains. The two mix freely through `types_of` and `substitute`, so a sensible design keeps `TypeList` at the boundary and uses vectors inside.

---

Extracted from [CppUtils26](https://github.com/excubiteur/CppUtils26). Public domain (Unlicense).
