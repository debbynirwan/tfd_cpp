[![CI](https://github.com/debbynirwan/tfd_cpp/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/debbynirwan/tfd_cpp/actions/workflows/ci.yml)
[![Codacy Badge](https://app.codacy.com/project/badge/Grade/d6826864d8894a0ea5c1aa27671e6239)](https://app.codacy.com/gh/debbynirwan/tfd_cpp/dashboard)
# tfd_cpp
Total-order Forward Decomposition Algorithm: an HTN Planner library.

This library provides the TFD algorithm - an HTN Planner so that developers can focus on writing Planning Domain and Planning Problem for their applications.

## Book and Python Implementation
The implementation of this algorithm is based on Total-order STN Planning in "Automated Planning: Theory & Practice" [book](https://www.amazon.sg/Automated-Planning-Practice-Malik-Ghallab/dp/1558608567).

This library is a C++17 version of Pyhop, whose successor is [GTPyhop](https://github.com/dananau/GTPyhop).

# Dependencies and Installation
## Dependencies
To build the library you will need to install the dependencies below:
* Compiler that supports C++17
* CMake 3.14 or newer
* GTest (for building unit tests)
## Installation
To compile and install the library, from the root directory, execute:

     mkdir build; cd build
     cmake ..
     make
     sudo make install

To run the unit tests, execute `ctest` in the same directory.

## Using the library in your project
After installing it, add this to your `CMakeLists.txt`:

    find_package(tfd_cpp REQUIRED)
    target_link_libraries(your_app PRIVATE tfd_cpp::tfd_cpp)

You can also copy or fetch the source into your project and use `add_subdirectory(tfd_cpp)` instead of `find_package`.

# Examples
In the [examples](examples) folder you can see one example that uses the library. The application that uses this library must implement the following:
* Planning Domain which has all methods and operators
* Planning Problem which has the initial state of the world and the task to be solved

To execute the example after building it, you can simply execute:

    ./examples/simple_travel

## Write your own Domain and Problem
You can follow the examples to write your own planning domain and problem. Some rules to keep in mind:
* A method returns its subtasks in the order in which they are executed. **Before version 0.2.0 this was the reverse order**, see the [changelog](CHANGELOG.md).
* If there is nothing to do, a method returns an empty list. If it does not apply, it returns `std::nullopt`.
* You can add several operators or methods with the same name. They are tried in the order in which you add them.
* A name can be used for operators or for methods, but not for both.

## Reading the result
* `FindPlan()` returns `std::nullopt` if there is no plan, and an empty plan if there is nothing to do.
* `TryToPlan()` returns an empty plan in both cases.
* Both throw `tfd_cpp::SearchDepthExceeded` if the search gets too deep, which usually means that a method keeps decomposing into itself. The limit is 20000 levels by default, where each decomposed method and each applied operator is one level. If you need longer plans, pass a higher limit as the second argument of `TFD`.

To see what the planner does, pass a function that receives the log messages:

    tfd.SetLogger([](const std::string& message) { std::cout << message << std::endl; });

# Documentation
If you're interested in understanding the concepts and algorithm you can read the blog post [here](https://towardsdatascience.com/total-order-forward-decomposition-an-htn-planner-cebae7555fff).

# Issues
Please report issues if you found bugs or raise a Pull Request.
