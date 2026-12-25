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

    // Tabs become 4 spaces, UTF-8 counts as one column, end of file still gets a marker.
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
        "1 |     x = \"é\";\n"
        "  |            ^\n"
        "1 |     x = \"é\";\n"
        "  |             ^\n");

    // A label over many lines.
    std::string_view call = "auto x = compute(a,\n                 b,\n                 c;\n";
    std::size_t from = call.find("compute");
    expect(
        ouch::render(
            {.message = "unclosed call",
             .labels =
                 {{.offset = from,
                   .length = call.find(';') - from,
                   .message = "this call is never closed"}}},
            {.name = "main.cpp", .text = call}),
        "error: unclosed call\n"
        " --> main.cpp:1:10\n"
        "  |\n"
        "1 |   auto x = compute(a,\n"
        "  |  __________^\n"
        "2 | |                  b,\n"
        "3 | |                  c;\n"
        "  | |__________________^--- this call is never closed\n");

    // Windows line breaks: a label on "\r\n" stays on its own line.
    std::string_view crlf = "ab\r\ncd\r\n";
    expect(
        ouch::render(
            {.message = "m", .labels = {{.offset = crlf.find('\n'), .length = 1}}},
            {.name = "w", .text = crlf}),
        "error: m\n"
        " --> w:1:3\n"
        "  |\n"
        "1 | ab\n"
        "  |   ^\n");

    std::println("all tests passed");
}
