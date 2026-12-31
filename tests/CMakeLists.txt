# Boost.UT, pinned to v2.3.1. Only its module interface is used, so the
# (non-existent) SOURCE_SUBDIR keeps its own CMake project out of this build.
include(FetchContent)
FetchContent_Declare(ut
    GIT_REPOSITORY https://github.com/boost-ext/ut.git
    GIT_TAG f923e6fe4b7542d75e0c4ee54ad0af6a5382a87c
    SOURCE_SUBDIR do-not-configure)
FetchContent_MakeAvailable(ut)

add_library(MetaUtils26TestSupport STATIC)
target_sources(MetaUtils26TestSupport PUBLIC
    FILE_SET CXX_MODULES BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR} ${ut_SOURCE_DIR}/include
    FILES TestSupport.cppm ${ut_SOURCE_DIR}/include/boost/ut.cppm)
target_link_libraries(MetaUtils26TestSupport PUBLIC MetaUtils26::MetaUtils26)

foreach(name ExpectedTuple OptionalTuple TypeList Helpers)
    add_executable(${name}Test ${name}Test.cpp)
    target_link_libraries(${name}Test PRIVATE MetaUtils26TestSupport)
    add_test(NAME ${name}Test COMMAND ${name}Test)
endforeach()
