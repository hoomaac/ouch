# ouch

A tiny single header C++23 library for pretty error reports.

```
error: unexpected "," in argument list
 --> main.cpp:3:27
  |
3 |     function(first, second,);
  |                           ^--- Here
  |
help: remove the last comma
```

## Use with CPM

```cmake
CPMAddPackage("gh:hoomaac/ouch@0.1.0")
target_link_libraries(my_app PRIVATE ouch::ouch)
```

## Example

```cpp
#include <ouch/ouch.hpp>

std::string_view code = "function(first, second,);";

ouch::report(
    {
        .message = "unexpected \",\" in argument list",
        .labels = {{.offset = code.find(",)"), .length = 1, .message = "Here"}},
        .help = "remove the last comma",
    },
    {.name = "main.cpp", .text = code});
```

- `ouch::report` prints to stderr with colors.
- `ouch::render` returns the report as a `std::string` (no colors by default).
- A `Diagnostic` can have many labels. Offsets and lengths are in bytes.
- A label can cover many lines:

```
error: unclosed call
 --> main.cpp:1:10
  |
1 |   auto x = compute(a,
  |  __________^
2 | |                  b,
3 | |                  c;
  | |__________________^--- never closed
```

## Change the output

All drawing is in `detail::Renderer` in `include/ouch/ouch.hpp`.
Each part of the report (header, location, source line, marker, help) is one small method,
and `run()` calls them in order. To add or remove a part, add or remove a method and its call.

## Build tests

```sh
cmake --workflow --preset debug   # configure, build and test
cmake --workflow --preset asan    # same, with address and undefined behavior sanitizers
```
