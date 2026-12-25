// ouch: a tiny single header library for pretty error reports.
#pragma once

#include <algorithm>
#include <cstddef>
#include <format>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <vector>

namespace ouch
{

enum class Severity
{
    Error,
    Warning,
    Note,
};

// A part of the source to point at. `offset` and `length` are in bytes.
struct Label
{
    std::size_t offset = 0;
    std::size_t length = 1;
    std::string message = {};
};

struct Diagnostic
{
    Severity severity = Severity::Error;
    std::string message;
    std::vector<Label> labels = {};
    std::optional<std::string> help = std::nullopt;
};

struct Source
{
    std::string_view name;
    std::string_view text;
};

namespace detail
{

inline constexpr std::string_view reset = "\x1b[0m";
inline constexpr std::string_view bold = "\x1b[1m";
inline constexpr std::string_view blue = "\x1b[1;34m";
inline constexpr std::string_view cyan = "\x1b[1;36m";

inline std::string_view severity_name(Severity s)
{
    switch (s)
    {
        case Severity::Error:
            return "error";
        case Severity::Warning:
            return "warning";
        case Severity::Note:
            return "note";
    }
    return "error";
}

inline std::string_view severity_color(Severity s)
{
    switch (s)
    {
        case Severity::Error:
            return "\x1b[1;31m";
        case Severity::Warning:
            return "\x1b[1;33m";
        case Severity::Note:
            return "\x1b[1;32m";
    }
    return "";
}

// UTF-8 continuation bytes do not take a column on screen.
inline bool is_continuation(char c)
{
    return (static_cast<unsigned char>(c) & 0xC0) == 0x80;
}

inline std::size_t width(std::string_view s)
{
    return static_cast<std::size_t>(std::ranges::count_if(
        s,
        [](char c)
        {
            return !is_continuation(c);
        }));
}

struct Location
{
    std::size_t line;            // 1 based
    std::size_t column;          // 1 based, in characters
    std::string_view text;       // the full line, without the line break
    std::size_t offset_in_line;  // in bytes
};

inline Location locate(std::string_view text, std::size_t offset)
{
    offset = std::min(offset, text.size());
    // rfind gives npos when there is no line break before, and npos + 1 is 0.
    std::size_t start = offset == 0 ? 0 : text.rfind('\n', offset - 1) + 1;
    std::size_t end = text.find('\n', start);
    if (end == std::string_view::npos)
    {
        end = text.size();
    }
    std::string_view line_text = text.substr(start, end - start);
    if (line_text.ends_with('\r'))
    {
        line_text.remove_suffix(1);
    }
    std::size_t in_line = offset - start;
    return {
        .line = static_cast<std::size_t>(std::ranges::count(text.substr(0, start), '\n')) + 1,
        .column = width(line_text.substr(0, std::min(in_line, line_text.size()))) + 1,
        .text = line_text,
        .offset_in_line = in_line,
    };
}

}  // namespace detail

// Builds the report as a string. Set `color` to add ANSI colors.
inline std::string render(const Diagnostic& diag, const Source& src, bool color = false)
{
    auto paint = [color](std::string_view code)
    {
        return color ? code : std::string_view{};
    };
    std::string_view r = paint(detail::reset);

    std::string out = std::format(
        "{}{}{}: {}{}{}\n", paint(detail::severity_color(diag.severity)),
        detail::severity_name(diag.severity), r, paint(detail::bold), diag.message, r);

    std::vector<Label> labels = diag.labels;
    std::ranges::sort(labels, {}, &Label::offset);

    std::size_t gutter = 1;
    for (const Label& label : labels)
    {
        auto loc = detail::locate(src.text, label.offset);
        gutter = std::max(gutter, std::to_string(loc.line).size());
    }

    std::string_view b = paint(detail::blue);
    if (!labels.empty())
    {
        auto first = detail::locate(src.text, labels.front().offset);
        out += std::format(
            "{:>{}}{}-->{} {}:{}:{}\n", "", gutter, b, r, src.name, first.line, first.column);
        out += std::format("{:>{}} {}|{}\n", "", gutter, b, r);
    }

    for (const Label& label : labels)
    {
        auto loc = detail::locate(src.text, label.offset);
        out += std::format("{}{:>{}} |{} {}\n", b, loc.line, gutter, r, loc.text);

        // Keep tabs from the source so the marker lines up in any terminal.
        std::string pad;
        for (char c : loc.text.substr(0, std::min(loc.offset_in_line, loc.text.size())))
        {
            if (c == '\t')
            {
                pad += '\t';
            }
            else if (!detail::is_continuation(c))
            {
                pad += ' ';
            }
        }

        // A label that goes past the end of the line stops at the end of the line.
        std::size_t marked = 1;
        if (loc.offset_in_line < loc.text.size())
        {
            marked = std::max<std::size_t>(
                1, detail::width(loc.text.substr(loc.offset_in_line, label.length)));
        }

        out += std::format(
            "{:>{}} {}|{} {}{}{}", "", gutter, b, r, pad, paint(detail::cyan),
            std::string(marked, '^'));
        if (!label.message.empty())
        {
            out += std::format("--- {}", label.message);
        }
        out += std::format("{}\n", r);
    }

    if (diag.help)
    {
        if (!labels.empty())
        {
            out += std::format("{:>{}} {}|{}\n", "", gutter, b, r);
        }
        out += std::format("{}help{}: {}\n", paint(detail::cyan), r, *diag.help);
    }
    return out;
}

// Prints the report to stderr with colors.
inline void report(const Diagnostic& diag, const Source& src, bool color = true)
{
    std::print(stderr, "{}", render(diag, src, color));
}

}  // namespace ouch
