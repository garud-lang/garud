#include "garud/error.hpp"

#include <algorithm>

namespace garud {

Span joinSpans(Span a, Span b) {
    if (a.line == 0) return b;
    if (b.line == 0) return a;
    if (a.line == b.line) {
        const int start = std::min(a.col, b.col);
        const int end = std::max(a.col + a.len, b.col + b.len);
        return Span{a.line, start, end - start};
    }
    return a.line < b.line ? a : b;
}

Diagnostic::Diagnostic(Phase p, std::string c, Span s, std::string m)
    : phase(p), code(std::move(c)), span(s), message(std::move(m)) {}

Diagnostic& Diagnostic::label(std::string text) { primaryLabel = std::move(text); return *this; }
Diagnostic& Diagnostic::secondary(Span s, std::string text) {
    secondaries.push_back(Label{s, std::move(text), false});
    return *this;
}
Diagnostic& Diagnostic::note(std::string text) { notes.push_back(std::move(text)); return *this; }
Diagnostic& Diagnostic::help(std::string text) { helps.push_back(std::move(text)); return *this; }
void Diagnostic::raise() { throw Error(std::move(*this)); }

namespace {

std::vector<std::string_view> splitLines(std::string_view src) {
    std::vector<std::string_view> lines;
    size_t start = 0;
    for (size_t i = 0; i <= src.size(); ++i) {
        if (i == src.size() || src[i] == '\n') {
            std::string_view l = src.substr(start, i - start);
            if (!l.empty() && l.back() == '\r') l.remove_suffix(1);
            lines.push_back(l);
            start = i + 1;
        }
    }
    return lines;
}

// Number of terminal cells taken by bytes [from, to) of `line` (UTF-8 continuation bytes take none).
int cells(std::string_view line, int from, int to) {
    int n = 0;
    for (int i = from; i < to && i < static_cast<int>(line.size()); ++i)
        if ((static_cast<unsigned char>(line[i]) & 0xC0) != 0x80) ++n;
    // columns past the end of the line (e.g. "end of file") still take one cell each
    if (to > static_cast<int>(line.size())) n += to - std::max(from, static_cast<int>(line.size()));
    return n;
}

// Spaces up to column `col` (1-based), keeping tabs so carets line up with the echoed source line.
std::string indentTo(std::string_view line, int col) {
    std::string out;
    for (int i = 0; i < col - 1; ++i) {
        if (i < static_cast<int>(line.size())) {
            const unsigned char c = static_cast<unsigned char>(line[i]);
            if (c == '\t') out += '\t';
            else if ((c & 0xC0) != 0x80) out += ' ';
        } else {
            out += ' ';
        }
    }
    return out;
}

}  // namespace

std::string renderDiagnostic(const Diagnostic& d, std::string_view source, const std::string& filename, ColorLevel color) {
    const auto P = [&](Style s, const std::string& text) { return paint(color, s, text); };
    const auto lines = splitLines(source);
    std::string out;
    const std::string head = (d.phase == Phase::Run ? "runtime error[" : "error[") + d.code + "]";
    out += P(Style::Error, head) + P(Style::Strong, ": " + d.message) + "\n";

    std::vector<Label> labels;
    labels.push_back(Label{d.span, d.primaryLabel, true});
    for (const auto& s : d.secondaries) labels.push_back(s);
    labels.erase(std::remove_if(labels.begin(), labels.end(),
                                [&](const Label& l) { return l.span.line < 1 || l.span.line > static_cast<int>(lines.size()); }),
                 labels.end());

    int width = 1;
    for (const auto& l : labels) width = std::max(width, static_cast<int>(std::to_string(l.span.line).size()));
    const std::string pad(width, ' ');
    const std::string bar = P(Style::Muted, "|");

    out += pad + P(Style::Muted, "-->") + " " + filename + ":" + std::to_string(d.span.line) + ":" + std::to_string(d.span.col) + "\n";
    out += pad + " " + bar + "\n";

    std::stable_sort(labels.begin(), labels.end(), [](const Label& a, const Label& b) { return a.span.line < b.span.line; });
    int lastLine = -1;
    for (size_t i = 0; i < labels.size(); ++i) {
        const Label& l = labels[i];
        const std::string_view line = lines[l.span.line - 1];
        if (l.span.line != lastLine) {
            if (lastLine != -1 && l.span.line > lastLine + 1) out += pad + P(Style::Muted, " ...") + "\n";
            std::string num = std::to_string(l.span.line);
            out += std::string(width - num.size(), ' ') + P(Style::Muted, num) + " " + bar + " " + std::string(line) + "\n";
            lastLine = l.span.line;
        }
        const int len = std::max(1, cells(line, l.span.col - 1, l.span.col - 1 + std::max(1, l.span.len)));
        std::string marker(len, l.primary ? '^' : '-');
        if (!l.text.empty()) marker += " " + l.text;
        out += pad + " " + bar + " " + indentTo(line, l.span.col) + P(l.primary ? Style::Error : Style::Secondary, marker) + "\n";
    }

    if (!d.notes.empty() || !d.helps.empty()) out += pad + " " + bar + "\n";
    const std::string eq = P(Style::Muted, "=");
    for (const auto& n : d.notes) out += pad + " " + eq + " " + P(Style::Secondary, "note:") + " " + n + "\n";
    for (const auto& h : d.helps) out += pad + " " + eq + " " + P(Style::Help, "help:") + " " + h + "\n";
    out += pad + " " + eq + " " + P(Style::Muted, "explain:") + " run `garud --explain " + d.code + "` for details\n";
    return out;
}

}  // namespace garud
