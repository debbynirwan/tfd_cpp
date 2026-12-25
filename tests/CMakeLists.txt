find_package(GTest REQUIRED)
include(GoogleTest)

set(EXAMPLES_DIR ${PROJECT_SOURCE_DIR}/examples)

add_executable(${TFD_CPP_LIBRARY}_test
    test_planning_domain.cpp
    test_planning_problem.cpp
    test_simple_travel.cpp
    test_tfd.cpp
    ${EXAMPLES_DIR}/simple_travel_domain.cpp
    ${EXAMPLES_DIR}/simple_travel_problem.cpp
)
target_include_directories(${TFD_CPP_LIBRARY}_test PRIVATE ${EXAMPLES_DIR})
target_link_libraries(${TFD_CPP_LIBRARY}_test PRIVATE ${TFD_CPP_LIBRARY} GTest::GTest)

gtest_discover_tests(${TFD_CPP_LIBRARY}_test)
