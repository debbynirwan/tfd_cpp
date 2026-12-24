# Changelog

## 0.2.0

### Breaking changes
* **Subtasks are executed in the order in which a method returns them.** They used to be executed from last to first. If you have written a domain for an earlier version, reverse the subtasks returned by your methods.
* A name can no longer be used for both an operator and a method. `AddOperator` and `AddMethod` throw `std::invalid_argument`.
* A search that gets deeper than a configurable limit throws `SearchDepthExceeded`. Endless recursion used to crash.
* The library no longer writes `tfd_cpp.log` or changes the Boost log settings of your application. Use `TFD::SetLogger` to see what the planner does.

### Added
* `TFD::FindPlan` tells "there is no plan" apart from "there is nothing to do".
* `make install`, and a CMake package for `find_package(tfd_cpp)`.

### Fixed
* Operators from failed branches no longer end up in the plan.
* A method can return no subtasks if there is nothing to do.
* Operators and methods are called once per step instead of twice.
* Long plans no longer overflow the stack.
* `simple_travel`: paying the driver keeps a valid state, taxi fares are no longer rounded down, and impossible taxi rides fail.

### Removed
* The dependency on Boost.
