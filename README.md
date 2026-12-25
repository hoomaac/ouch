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

## Build tests

```sh
cmake -S . -B build && cmake --build build && ctest --test-dir build
```
