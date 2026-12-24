cmake_minimum_required(VERSION 3.14)
project(tfd_cpp VERSION 0.2.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

#---- Project Name Alias ----
set(TFD_CPP_LIBRARY ${PROJECT_NAME})

#---- Enable C++17 ----
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

#---- project configuration ----
# Examples and tests are only built by default if this is not part of another project.
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(TFD_CPP_IS_TOP_LEVEL ON)
else()
    set(TFD_CPP_IS_TOP_LEVEL OFF)
endif()

option(BUILD_SHARED_LIBS "Build shared libraries" OFF)
option(BUILD_EXAMPLES "Build implementation examples" ${TFD_CPP_IS_TOP_LEVEL})
option(BUILD_UNIT_TESTS "Build the unit tests" ${TFD_CPP_IS_TOP_LEVEL})

#---- Library ----
add_library(${TFD_CPP_LIBRARY}
    tfd_cpp/planning_domain.cpp
    tfd_cpp/planning_problem.cpp
    tfd_cpp/tfd.cpp
)
add_library(${TFD_CPP_LIBRARY}::${TFD_CPP_LIBRARY} ALIAS ${TFD_CPP_LIBRARY})

target_compile_features(${TFD_CPP_LIBRARY} PUBLIC cxx_std_17)
target_include_directories(${TFD_CPP_LIBRARY} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/tfd_cpp>)

#---- Installation ----
set(TFD_CPP_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/tfd_cpp)

install(TARGETS ${TFD_CPP_LIBRARY} EXPORT tfd_cppConfig
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/tfd_cpp)
install(EXPORT tfd_cppConfig NAMESPACE tfd_cpp:: DESTINATION ${TFD_CPP_CMAKE_DIR})

write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/tfd_cppConfigVersion.cmake
    COMPATIBILITY SameMinorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/tfd_cppConfigVersion.cmake DESTINATION ${TFD_CPP_CMAKE_DIR})

#---- Examples and Tests ----
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(BUILD_UNIT_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
