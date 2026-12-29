# MetaUtils26

C++26 metaprogramming utilities: TypeList, ExpectedTuple, OptionalTuple, FixedString and reflection helpers.

## Requirements

GCC 16.2 (`-freflection`, `import std`), CMake 4.5+, Ninja, Conan 2.
Boost 1.91 (Mp11), fetched by Conan.

## Build

```sh
conan profile detect --exist-ok
conan create . -pr conan/profiles/gcc16 --build=missing   # package, run examples and test_package
conan build  . -pr conan/profiles/gcc16 --build=missing   # work inside this repo
```

Add `-c tools.build:skip_test=True` to leave the examples out.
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

## Examples

`ExpectedTuple`, `OptionalTuple`, `TypeListTutorial`.

Extracted from [CppUtils26](https://github.com/excubiteur/CppUtils26). Public domain (Unlicense).
