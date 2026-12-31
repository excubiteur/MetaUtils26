cmake_minimum_required(VERSION 4.5)
project(MetaUtils26 VERSION 0.1.0 LANGUAGES CXX)

# CMake fails to detect libstdc++ on some setups and then disables import std.
execute_process(
    COMMAND ${CMAKE_CXX_COMPILER} -print-file-name=libstdc++.modules.json
    OUTPUT_VARIABLE CMAKE_CXX_STDLIB_MODULES_JSON
    OUTPUT_STRIP_TRAILING_WHITESPACE)
set(CMAKE_CXX_COMPILER_IMPORT_STD_ERROR_MESSAGE "")

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_CXX_MODULE_STD ON)   # needs Ninja
if(NOT DEFINED CMAKE_POSITION_INDEPENDENT_CODE)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()
add_compile_options(-freflection)

option(METAUTILS26_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
option(METAUTILS26_BUILD_TESTS "Build the unit tests (fetches Boost.UT)" ${PROJECT_IS_TOP_LEVEL})
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

find_package(Boost CONFIG REQUIRED)

add_library(MetaUtils26 STATIC)
add_library(MetaUtils26::MetaUtils26 ALIAS MetaUtils26)
set_target_properties(MetaUtils26 PROPERTIES EXPORT_NAME MetaUtils26)
target_sources(MetaUtils26 PUBLIC
    FILE_SET CXX_MODULES BASE_DIRS src FILES
        src/MetaUtils26.cppm
        src/ExpectedTuple.cppm
        src/FindFunction.cppm
        src/FixedString.cppm
        src/MiscTraits.cppm
        src/OptionalTuple.cppm
        src/TemplateTraits.cppm
        src/TypeList.cppm)
target_compile_features(MetaUtils26 PUBLIC cxx_std_26)
target_compile_options(MetaUtils26 PUBLIC -freflection)
target_link_libraries(MetaUtils26 PUBLIC Boost::headers)

if(METAUTILS26_BUILD_EXAMPLES)
    enable_testing()
    add_executable(ExpectedTuple examples/ExpectedTuple.cpp)
    target_link_libraries(ExpectedTuple PRIVATE MetaUtils26::MetaUtils26)
    add_test(NAME ExpectedTuple COMMAND ExpectedTuple)
    add_executable(OptionalTuple examples/OptionalTuple.cpp)
    target_link_libraries(OptionalTuple PRIVATE MetaUtils26::MetaUtils26)
    add_test(NAME OptionalTuple COMMAND OptionalTuple)
    add_executable(TypeListTutorial examples/TypeListTutorial.cpp)
    target_link_libraries(TypeListTutorial PRIVATE MetaUtils26::MetaUtils26)
    add_test(NAME TypeListTutorial COMMAND TypeListTutorial)
endif()

if(METAUTILS26_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

install(TARGETS MetaUtils26 EXPORT MetaUtils26Targets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    FILE_SET CXX_MODULES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/MetaUtils26)
set(config_dir ${CMAKE_INSTALL_LIBDIR}/cmake/MetaUtils26)
install(EXPORT MetaUtils26Targets NAMESPACE MetaUtils26::
    DESTINATION ${config_dir} CXX_MODULES_DIRECTORY modules)
configure_package_config_file(cmake/MetaUtils26Config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/MetaUtils26Config.cmake INSTALL_DESTINATION ${config_dir})
write_basic_package_version_file(MetaUtils26ConfigVersion.cmake COMPATIBILITY SameMinorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/MetaUtils26Config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/MetaUtils26ConfigVersion.cmake
    DESTINATION ${config_dir})
install(FILES LICENSE DESTINATION licenses)
