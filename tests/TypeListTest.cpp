// Unit tests for examples/TypeListTutorial.cpp, one suite per tutorial section.

import MetaUtils26;
import TestSupport;

using namespace MetaUtils26;
using namespace boost::ut;
using TestSupport::ExpectType;
namespace mp11 = TestSupport::mp11;

namespace {

using Numbers = TypeList<char, int, long, float, double>;

// ---------------------------------------------------------------------------
// 1. Construction
// ---------------------------------------------------------------------------

suite<"TypeListConstruction"> typeListConstructionSuite = [] {
  "exposes underlying mp11 list"_test = [] {
    ExpectType<Numbers::type,
               mp11::mp_list<char, int, long, float, double>>();
  };

  "as type list converts any template of types"_test = [] {
    ExpectType<AsTypeList<std::tuple<int, char>>, TypeList<int, char>>();
  };

  "copy params to converts back"_test = [] {
    ExpectType<TypeList<int, char>::CopyParamsTo<std::variant>,
               std::variant<int, char>>();
  };

  "append takes a list"_test = [] {
    ExpectType<TypeList<int>::Append<TypeList<char, long>>,
               TypeList<int, char, long>>();
    ExpectType<TypeList<int>::Append<std::tuple<char>>, TypeList<int, char>>();
  };

  "unique keeps first occurrence"_test = [] {
    ExpectType<TypeList<int, char, int, char>::Unique, TypeList<int, char>>();
  };
};

// ---------------------------------------------------------------------------
// 2. Queries and access
// ---------------------------------------------------------------------------

template <typename T>
concept HasFirst = requires { typename T::First; };

template <typename T>
concept HasLast = requires { typename T::Last; };

suite<"TypeListQueries"> typeListQueriesSuite = [] {
  "reports size and emptiness"_test = [] {
    expect(eq(Numbers::size, 5uz));
    expect(not Numbers::empty);
    ExpectType<Numbers::Size, mp11::mp_size_t<5>>();
    ExpectType<Numbers::Empty, mp11::mp_false>();
  };

  "accesses elements"_test = [] {
    ExpectType<Numbers::First, char>();
    ExpectType<Numbers::Last, double>();
    ExpectType<Numbers::GetItem<2>, long>();
  };

  "empty list has no first or last"_test = [] {
    expect(TypeList<>::empty);
    expect(eq(TypeList<>::size, 0uz));
    expect(not HasFirst<TypeList<>>);
    expect(not HasLast<TypeList<>>);
    expect(HasFirst<TypeList<int>>);
    expect(HasLast<TypeList<int>>);
  };
};

// ---------------------------------------------------------------------------
// 3. Predicates
// ---------------------------------------------------------------------------

struct Abstract {
  virtual void run() = 0;
};

suite<"TypeListPredicates"> typeListPredicatesSuite = [] {
  "accepts named traits"_test = [] {
    expect((Numbers::AllOf<std::is_arithmetic>::value));
    expect((Numbers::AnyOf<std::is_floating_point>::value));
  };

  "accepts inline lambdas"_test = [] {
    expect((Numbers::AnyOfUsingPredicateReturningMetaBool<
                 []<typename T>(MetaIdentity<T>) {
                   return MetaBool<(sizeof(T) <= 2)>{};
                 }>::value));
    expect((Numbers::AllOfUsingPredicateReturningMetaBool<
                 []<typename T>(MetaIdentity<T>) {
                   return MetaBool<std::is_signed_v<T> ||
                                   std::is_floating_point_v<T>>{};
                 }>::value));
  };

  "empty list satisfies all but not any"_test = [] {
    expect((TypeList<>::AllOf<std::is_integral>::value));
    expect(not (TypeList<>::AnyOf<std::is_integral>::value));
  };

  "lambdas see the exact element type"_test = [] {
    expect((TypeList<const int>::AnyOfUsingPredicateReturningMetaBool<
            []<typename T>(MetaIdentity<T>) {
              return MetaBool<std::is_const_v<T>>{};
            }>::value));
  };

  "lambdas accept elements that cannot be passed by value"_test = [] {
    using Awkward = TypeList<void, Abstract, int[], int(), int&, const int>;

    // Comparing what the lambda deduced with the original list checks that
    // nothing decayed on the way in.
    ExpectType<Awkward::FilterWithCallableReturningMetaBool<
                   []<typename T>(MetaIdentity<T>) { return MetaTrue{}; }>,
               Awkward>();
    ExpectType<Awkward::TransformToCallableReturnType<
                   []<typename T>(MetaIdentity<T>) {
                     return MetaIdentity<T>{};
                   }>,
               TypeList<MetaIdentity<void>, MetaIdentity<Abstract>,
                        MetaIdentity<int[]>, MetaIdentity<int()>,
                        MetaIdentity<int&>, MetaIdentity<const int>>>();
  };
};

// ---------------------------------------------------------------------------
// 4. Filtering
// ---------------------------------------------------------------------------

suite<"TypeListFiltering"> typeListFilteringSuite = [] {
  "filters by named trait"_test = [] {
    ExpectType<Numbers::Filter<std::is_floating_point>,
               TypeList<float, double>>();
  };

  "filters by inline lambda"_test = [] {
    ExpectType<Numbers::FilterWithCallableReturningMetaBool<
                   []<typename T>(MetaIdentity<T>) { return MetaBool<(sizeof(T) == 4)>{}; }>,
               TypeList<int, float>>();
  };
};

// ---------------------------------------------------------------------------
// 5. Transforming
// ---------------------------------------------------------------------------

template <typename T>
using WithPointer = TypeList<T, T*>;

suite<"TypeListTransforming"> typeListTransformingSuite = [] {
  "transforms by named alias"_test = [] {
    ExpectType<TypeList<int, char>::Transform<std::add_pointer_t>,
               TypeList<int*, char*>>();
  };

  "transforms by lambda return type"_test = [] {
    ExpectType<TypeList<int, char>::TransformToCallableReturnType<
                   []<typename T>(MetaIdentity<T>) -> const T* { return {}; }>,
               TypeList<const int*, const char*>>();
  };

  "allows result types without default value"_test = [] {
    ExpectType<TypeList<int>::TransformToCallableReturnType<
                   []<typename T>(MetaIdentity<T>) -> std::reference_wrapper<T> {
                     std::unreachable();
                   }>,
               TypeList<std::reference_wrapper<int>>>();
  };

  "branches with if constexpr"_test = [] {
    ExpectType<TypeList<char, float>::TransformToCallableReturnType<
                   []<typename T>(MetaIdentity<T>) {
                     if constexpr (std::is_integral_v<T>)
                       return 0LL;
                     else
                       return 0.0L;
                   }>,
               TypeList<long long, long double>>();
  };

  "join flattens one level of type lists"_test = [] {
    using Nested =
        TypeList<int, TypeList<char, TypeList<long>>, std::tuple<float>>;

    ExpectType<Nested::Join,
               TypeList<int, char, TypeList<long>, std::tuple<float>>>();
  };

  "transform many by lambda filters and maps"_test = [] {
    ExpectType<TypeList<int, float, char>::TransformManyToCallableReturnType<
                   []<typename T>(MetaIdentity<T>) {
                     if constexpr (std::is_integral_v<T>)
                       return TypeList<T, T*>{};
                     else
                       return TypeList<>{};
                   }>,
               TypeList<int, int*, char, char*>>();
  };

  "transform many by named alias"_test = [] {
    ExpectType<TypeList<int>::TransformMany<WithPointer>, TypeList<int, int*>>();
  };

  "operations chain"_test = [] {
    ExpectType<Numbers::Filter<std::is_integral>
                   ::Transform<std::make_unsigned_t>
                   ::Append<TypeList<bool>>,
               TypeList<unsigned char, unsigned, unsigned long, bool>>();
  };
};

// ---------------------------------------------------------------------------
// 6. Folding values out
// ---------------------------------------------------------------------------

suite<"TypeListValues"> typeListValuesSuite = [] {
  "wraps values in types"_test = [] {
    expect(eq(MetaValue<42>::value, 42));
    expect(eq(MetaString<"abc">::value, std::string_view{"abc"}));
  };

  "folds types into an array"_test = [] {
    static constexpr auto& sizes =
        TypeList<char, std::int32_t, std::int64_t>
            ::TransformToCallableReturnType<[]<typename T>(MetaIdentity<T>) {
              return MetaValue<sizeof(T)>{};
            }>
            ::CopyParamsTo<GetValuesFromTypes>
            ::cast<std::size_t>;

    ExpectType<decltype(sizes), const std::size_t(&)[3]>();
    expect(std::ranges::equal(sizes, std::array{1uz, 4uz, 8uz}));
  };

  "accepts any type with static value"_test = [] {
    expect(std::ranges::equal(
        GetValuesFromTypes<MetaTrue, MetaFalse>::cast<int>, std::array{1, 0}));
  };
};

// ---------------------------------------------------------------------------
// 7. Runtime iteration
// ---------------------------------------------------------------------------

struct Circle {
  static constexpr std::string_view name = "circle";
  int sides = 0;
};
struct Square {
  static constexpr std::string_view name = "square";
  int sides = 4;
};
using Shapes = TypeList<Circle, Square>;

suite<"TypeListIteration"> typeListIterationSuite = [] {
  "do for each visits value initialised elements in order"_test = [] {
    std::vector<std::pair<std::string_view, int>> visited;

    Shapes::DoForEach([&visited](auto shape) {
      visited.emplace_back(shape.name, shape.sides);
    });

    const std::vector<std::pair<std::string_view, int>> expected{
        {"circle", 0}, {"square", 4}};
    expect(visited == expected);
  };

  "do for each with index passes index and wrapped type"_test = [] {
    std::vector<std::size_t> indices;
    std::vector<std::type_index> types;

    // void and int& cannot be constructed, so only the wrapper is passed.
    TypeList<void, int&, std::string>::DoForEachWithIndex(
        [&]<typename I, typename Id>(I, Id) {
          static constexpr std::size_t index = I::value;
          indices.push_back(index);
          types.emplace_back(typeid(Id));
        });

    expect(indices == std::vector{0uz, 1uz, 2uz});
    const std::vector<std::type_index> expected{
        typeid(MetaIdentity<void>),
        typeid(MetaIdentity<int&>),
        typeid(MetaIdentity<std::string>)};
    expect(types == expected);
  };
};

// ---------------------------------------------------------------------------
// 8. Runtime indexing
// ---------------------------------------------------------------------------

std::string_view shapeName(std::size_t i) {
  return Shapes::WithRuntimeIndex(
      i, []<typename S>(S) { return S::name; });
}

suite<"TypeListIndexing"> typeListIndexingSuite = [] {
  "maps runtime index to type"_test = [] {
    expect(eq(shapeName(0), std::string_view{"circle"}));
    expect(eq(shapeName(1), std::string_view{"square"}));
  };

  "passes value initialised element"_test = [] {
    std::optional<std::type_index> type;
    std::optional<double> received;

    TypeList<int, double>::WithRuntimeIndex(1, [&]<typename T>(T value) {
      type = typeid(T);
      received = value;
    });

    expect(type == std::type_index(typeid(double)));
    expect(received == std::optional{0.0});
  };
};

// ---------------------------------------------------------------------------
// 9. Use in templates
// ---------------------------------------------------------------------------

template <typename List>
using IntegralPointers = typename List::template Filter<
    std::is_integral>::template Transform<std::add_pointer_t>;

template <typename List, std::size_t Limit>
using NoBiggerThan =
    typename List::template FilterWithCallableReturningMetaBool<
        []<typename T>(MetaIdentity<T>) {
          return MetaBool<(sizeof(T) <= Limit)>{};
        }>;

suite<"TypeListInTemplates"> typeListInTemplatesSuite = [] {
  "chains on a template parameter"_test = [] {
    ExpectType<IntegralPointers<Numbers>, TypeList<char*, int*, long*>>();
  };

  "lambda uses enclosing template parameters"_test = [] {
    ExpectType<NoBiggerThan<Numbers, 1>, TypeList<char>>();
    ExpectType<NoBiggerThan<Numbers, 4>, TypeList<char, int, float>>();
  };
};

}  // namespace

int main() {}
