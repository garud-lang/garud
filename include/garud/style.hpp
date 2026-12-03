#pragma once

#include <cstdio>
#include <string>
#include <string_view>

namespace garud {

// How much color terminal output may use.
enum class ColorLevel { None, Ansi256, TrueColor };

// The --color option.
enum class ColorMode { Auto, Always, Never };

// Semantic roles. Each maps to one color of the Garud palette.
enum class Style {
    Error,      // ember   #E85D2A  error headlines and primary markers
    Secondary,  // gold    #F2B84B  secondary markers and notes
    Help,       // jade    #6FB0A3  suggested fixes
    Muted,      // stone   #8F8579  gutters, locations and the explain hint
    Strong,     // bold, no color   the error message itself
};

// Wraps `text` in the escape sequences for `style`. Returns `text` unchanged when `level` is None.
std::string paint(ColorLevel level, Style style, std::string_view text);

// Decides how to color output written to `stream`. In Auto mode color is used only when the stream is a
// terminal, NO_COLOR is unset or empty, and TERM is not "dumb". Always and Never ignore the environment.
ColorLevel resolveColor(ColorMode mode, std::FILE* stream);

}  // namespace garud
