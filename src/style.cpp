#include "garud/style.hpp"

#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace garud {

namespace {

struct Rgb { int r, g, b; int xterm; };

Rgb colorOf(Style s) {
    switch (s) {
        case Style::Error:     return {232, 93, 42, 202};
        case Style::Secondary: return {242, 184, 75, 215};
        case Style::Help:      return {111, 176, 163, 73};
        case Style::Muted:     return {143, 133, 121, 245};
        case Style::Strong:    break;
    }
    return {0, 0, 0, 0};
}

bool isTerminal(std::FILE* stream) {
#ifdef _WIN32
    if (!_isatty(_fileno(stream))) return false;
    HANDLE h = reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(stream)));
    DWORD mode = 0;
    if (h == INVALID_HANDLE_VALUE || !GetConsoleMode(h, &mode)) return false;
    return SetConsoleMode(h, mode | 0x0004) != 0;  // ENABLE_VIRTUAL_TERMINAL_PROCESSING
#else
    return isatty(fileno(stream)) != 0;
#endif
}

ColorLevel capability() {
#ifdef _WIN32
    return ColorLevel::TrueColor;
#else
    const char* ct = std::getenv("COLORTERM");
    if (ct && (std::strstr(ct, "truecolor") || std::strstr(ct, "24bit"))) return ColorLevel::TrueColor;
    return ColorLevel::Ansi256;
#endif
}

}  // namespace

std::string paint(ColorLevel level, Style style, std::string_view text) {
    if (level == ColorLevel::None || text.empty()) return std::string(text);
    std::string out = "\x1b[";
    if (style == Style::Strong) {
        out += "1";
    } else {
        const Rgb c = colorOf(style);
        if (style == Style::Error) out += "1;";
        if (level == ColorLevel::TrueColor)
            out += "38;2;" + std::to_string(c.r) + ";" + std::to_string(c.g) + ";" + std::to_string(c.b);
        else
            out += "38;5;" + std::to_string(c.xterm);
    }
    out += "m";
    out += text;
    out += "\x1b[0m";
    return out;
}

ColorLevel resolveColor(ColorMode mode, std::FILE* stream) {
    if (mode == ColorMode::Never) return ColorLevel::None;
    if (mode == ColorMode::Always) return capability();
    if (!isTerminal(stream)) return ColorLevel::None;
    const char* no = std::getenv("NO_COLOR");
    if (no && *no) return ColorLevel::None;
    const char* term = std::getenv("TERM");
    if (term && std::strcmp(term, "dumb") == 0) return ColorLevel::None;
    return capability();
}

}  // namespace garud
