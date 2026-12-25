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
}
