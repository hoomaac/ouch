#include <cassert>
#include <ouch/ouch.hpp>
#include <print>

static void expect(const std::string& got, std::string_view want)
{
    if (got != want)
    {
        std::println(stderr, "--- want:\n{}--- got:\n{}", want, got);
        assert(false);
    }
}

int main()
{
    std::string_view code = "a\nb\nfunction(first, second,);\n";
    ouch::Source src{.name = "main.cpp", .text = code};

    // One label with help.
    expect(
        ouch::render(
            {
                .message = "unexpected \",\" in argument list",
                .labels = {{.offset = code.find(",)"), .length = 1, .message = "Here"}},
                .help = "remove the last comma",
            },
            src),
        "error: unexpected \",\" in argument list\n"
        " --> main.cpp:3:23\n"
        "  |\n"
        "3 | function(first, second,);\n"
        "  |                       ^--- Here\n"
        "  |\n"
        "help: remove the last comma\n");

    // No labels, just a message.
    expect(
        ouch::render({.severity = ouch::Severity::Warning, .message = "empty file"}, src),
        "warning: empty file\n");

    // A wide label, and labels given out of order.
    expect(
        ouch::render(
            {
                .message = "bad",
                .labels =
                    {{.offset = code.find("second"), .length = 6, .message = "two"},
                     {.offset = 0, .length = 1}},
            },
            src),
        "error: bad\n"
        " --> main.cpp:1:1\n"
        "  |\n"
        "1 | a\n"
        "  | ^\n"
        "3 | function(first, second,);\n"
        "  |                 ^^^^^^--- two\n");

    // Tabs are kept, UTF-8 counts as one column, end of file still gets a marker.
    std::string_view tricky = "\tx = \"é\";";
    expect(
        ouch::render(
            {.message = "m",
             .labels =
                 {{.offset = tricky.find(';'), .length = 1},
                  {.offset = tricky.size(), .length = 1}}},
            {.name = "t", .text = tricky}),
        "error: m\n"
        " --> t:1:9\n"
        "  |\n"
        "1 | \tx = \"é\";\n"
        "  | \t       ^\n"
        "1 | \tx = \"é\";\n"
        "  | \t        ^\n");

    std::println("all tests passed");
}
