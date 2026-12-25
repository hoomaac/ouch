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

inline std::string expand_tabs(std::string_view s)
{
    std::string out;
    for (char c : s)
    {
        if (c == '\t')
        {
            out += "    ";
        }
        else
        {
            out += c;
        }
    }
    return out;
}

// How many columns `s` takes on screen.
inline std::size_t display_width(std::string_view s)
{
    return width(expand_tabs(s));
}

struct Location
{
    std::size_t line;            // 1 based
    std::size_t column;          // 1 based, in characters
    std::string_view text;       // the full line, without the line break
    std::size_t line_start;      // in bytes, from the start of the source
    std::size_t offset_in_line;  // in bytes, never past the end of `text`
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
    std::size_t in_line = std::min(offset - start, line_text.size());
    return {
        .line = static_cast<std::size_t>(std::ranges::count(text.substr(0, start), '\n')) + 1,
        .column = width(line_text.substr(0, in_line)) + 1,
        .text = line_text,
        .line_start = start,
        .offset_in_line = in_line,
    };
}

// draws the report piece by piece, each method is one part of the output
struct Renderer
{
    const Source& src;
    bool color;
    std::size_t gutter = 1;
    std::string out = {};

    std::string run(const Diagnostic& diag)
    {
        std::vector<Label> labels = diag.labels;
        std::ranges::sort(labels, {}, &Label::offset);
        for (const Label& label : labels)
        {
            gutter = std::max(gutter, std::to_string(last(label).line).size());
        }

        header(diag);
        if (!labels.empty())
        {
            location(first(labels.front()));
            empty_line();
        }
        for (const Label& label : labels)
        {
            if (first(label).line == last(label).line)
            {
                single_line_label(label);
            }
            else
            {
                multi_line_label(label);
            }
        }
        if (diag.help)
        {
            if (!labels.empty())
            {
                empty_line();
            }
            help(*diag.help);
        }
        return out;
    }

    // error: message
    void header(const Diagnostic& diag)
    {
        out += std::format(
            "{}{}{}: {}{}{}\n", paint(severity_color(diag.severity)), severity_name(diag.severity),
            paint(reset), paint(bold), diag.message, paint(reset));
    }

    //  --> file:line:column
    void location(const Location& loc)
    {
        out += std::format(
            "{:>{}}{}-->{} {}:{}:{}\n", "", gutter, paint(blue), paint(reset), src.name, loc.line,
            loc.column);
    }

    //   |
    void empty_line()
    {
        out += std::format("{:>{}} {}|{}\n", "", gutter, paint(blue), paint(reset));
    }

    // 15 | function(first, second,);
    void source_line(const Location& loc, std::string_view prefix)
    {
        out += std::format(
            "{}{:>{}} |{} {}{}{}{}\n", paint(blue), loc.line, gutter, paint(reset), paint(cyan),
            prefix, paint(reset), expand_tabs(loc.text));
    }

    //    |        ^^^--- message
    void marker(std::string_view drawing, std::string_view message)
    {
        out += std::format(
            "{:>{}} {}|{} {}{}", "", gutter, paint(blue), paint(reset), paint(cyan), drawing);
        if (!message.empty())
        {
            out += std::format("--- {}", message);
        }
        out += std::format("{}\n", paint(reset));
    }

    // 3 | function(first, second,);
    //   |                       ^--- message
    void single_line_label(const Label& label)
    {
        Location loc = first(label);
        source_line(loc, "");
        std::size_t pad = display_width(loc.text.substr(0, loc.offset_in_line));
        std::size_t marks = std::max<std::size_t>(
            1, display_width(loc.text.substr(loc.offset_in_line, label.length)));
        marker(std::string(pad, ' ') + std::string(marks, '^'), label.message);
    }

    // 1 |   auto x = compute(a,
    //   |  __________^
    // 2 | |                  b);
    //   | |___________________^--- message
    void multi_line_label(const Label& label)
    {
        Location start = first(label);
        Location end = last(label);
        source_line(start, "  ");
        marker(" " + underline(start) + "^", "");
        // prints the whole span for now, might need to cut the middle if spans get huge
        std::size_t pos = start.line_start;
        for (std::size_t n = start.line + 1; n < end.line; ++n)
        {
            pos = src.text.find('\n', pos) + 1;
            source_line(locate(src.text, pos), "| ");
        }
        source_line(end, "| ");
        marker("|" + underline(end) + "^", label.message);
    }

    // help: message
    void help(std::string_view message)
    {
        out += std::format("{}help{}: {}\n", paint(cyan), paint(reset), message);
    }

    Location first(const Label& label) const
    {
        return locate(src.text, label.offset);
    }

    Location last(const Label& label) const
    {
        return locate(src.text, label.offset + std::max<std::size_t>(label.length, 1) - 1);
    }

    // The "____" from the bar on the left up to the column of `loc`.
    static std::string underline(const Location& loc)
    {
        return std::string(display_width(loc.text.substr(0, loc.offset_in_line)) + 1, '_');
    }

    std::string_view paint(std::string_view code) const
    {
        return color ? code : std::string_view{};
    }
};

}  // namespace detail

// Builds the report as a string. Set `color` to add ANSI colors.
inline std::string render(const Diagnostic& diag, const Source& src, bool color = false)
{
    return detail::Renderer{.src = src, .color = color}.run(diag);
}

// Prints the report to stderr with colors.
inline void report(const Diagnostic& diag, const Source& src, bool color = true)
{
    std::print(stderr, "{}", render(diag, src, color));
}

}  // namespace ouch
