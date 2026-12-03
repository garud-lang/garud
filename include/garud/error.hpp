#pragma once

#include <exception>
#include <string>
#include <string_view>
#include <vector>

#include "garud/style.hpp"

namespace garud {

// A position in the source. Lines and columns are 1-based; `col` counts bytes.
struct Span {
    int line = 0;
    int col = 0;
    int len = 1;
};

// Smallest span covering both `a` and `b` (only the first line is kept when they differ).
Span joinSpans(Span a, Span b);

enum class Phase { Lex, Parse, Check, Run };

struct Label {
    Span span;
    std::string text;
    bool primary = true;
};

// A compiler or runtime message with a code such as "E0301". Build it with the
// chained setters and finish with raise(), which throws garud::Error.
class Diagnostic {
public:
    Diagnostic(Phase phase, std::string code, Span span, std::string message);

    Diagnostic& label(std::string text);                   // text for the primary span
    Diagnostic& secondary(Span span, std::string text);    // an extra labelled location
    Diagnostic& note(std::string text);
    Diagnostic& help(std::string text);
    [[noreturn]] void raise();

    Phase phase;
    std::string code;
    Span span;
    std::string message;
    std::string primaryLabel;
    std::vector<Label> secondaries;
    std::vector<std::string> notes;
    std::vector<std::string> helps;
};

class Error : public std::exception {
public:
    explicit Error(Diagnostic d) : diag(std::move(d)) {}
    const char* what() const noexcept override { return diag.message.c_str(); }
    Diagnostic diag;
};

// Renders a diagnostic with a coded headline, the source location and the offending source lines.
// With a ColorLevel other than None the output carries ANSI colors; the layout and column positions are the same.
std::string renderDiagnostic(const Diagnostic& d, std::string_view source, const std::string& filename,
                             ColorLevel color = ColorLevel::None);

}  // namespace garud
