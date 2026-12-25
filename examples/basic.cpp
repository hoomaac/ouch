#include <ouch/ouch.hpp>

int main()
{
    std::string_view code = "int main()\n{\n    function(first, second,);\n}\n";

    ouch::report(
        {
            .message = "unexpected \",\" in argument list",
            .labels = {{.offset = code.find(",)"), .length = 1, .message = "Here"}},
            .help = "remove the last comma",
        },
        {.name = "main.cpp", .text = code});

    std::string_view call = "auto x = compute(a,\n                 b,\n                 c;\n";
    std::size_t from = call.find("compute");

    ouch::report(
        {
            .message = "unclosed call",
            .labels =
                {{.offset = from, .length = call.find(';') - from, .message = "never closed"}},
            .help = "add \")\" after the last argument",
        },
        {.name = "main.cpp", .text = call});
}
