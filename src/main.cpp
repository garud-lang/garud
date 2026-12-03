#include <pthread.h>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <sstream>

#include "garud/checker.hpp"
#include "garud/error.hpp"
#include "garud/explain.hpp"
#include "garud/interpreter.hpp"
#include "garud/lexer.hpp"
#include "garud/parser.hpp"
#include "garud/style.hpp"

namespace {

constexpr const char* kVersion = "garud 0.1.0-beta";

enum ExitCode { kOk = 0, kCompileError = 1, kRuntimeError = 2, kUsage = 64, kIo = 66 };

void usage(std::ostream& os) {
    os << "usage: garud [options] <file.grd>\n"
          "\n"
          "options:\n"
          "  --check            check the program without running it\n"
          "  --explain <CODE>   show the long explanation of an error code, e.g. E0401\n"
          "  --codes            list all error codes\n"
          "  --color <when>     color diagnostics: auto (default), always or never\n"
          "  -h, --help         show this help\n"
          "  -V, --version      show the version\n"
          "\n"
          "Use `-` as the file name to read the program from standard input.\n"
          "In auto mode color is used only on a terminal and is disabled by NO_COLOR.\n"
          "exit status: 0 ok, 1 compile error, 2 runtime error, 64 usage error, 66 file error\n";
}

int explain(const std::string& arg, garud::ColorLevel color) {
    std::string code = arg;
    for (auto& c : code) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    const garud::CodeInfo* info = garud::findCodeInfo(code);
    if (!info) {
        std::cerr << "garud: unknown error code `" << arg << "` (see `garud --codes`)\n";
        return kUsage;
    }
    std::cout << garud::paint(color, garud::Style::Error, "error[" + std::string(info->code) + "]")
              << garud::paint(color, garud::Style::Strong, ": " + std::string(info->title)) << "\n\n"
              << info->text << "\n";
    return kOk;
}

int runFile(const std::string& path, bool checkOnly, garud::ColorMode colorMode) {
    std::string source;
    if (path == "-") {
        source.assign(std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>());
    } else {
        std::ifstream f(path, std::ios::binary);
        if (!f) {
            std::cerr << "garud: cannot read `" << path << "`: " << std::strerror(errno) << "\n";
            return kIo;
        }
        source.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    }
    if (source.compare(0, 3, "\xEF\xBB\xBF") == 0) source.erase(0, 3);  // UTF-8 byte order mark

    const std::string shown = path == "-" ? "<stdin>" : path;
    bool compiled = false;
    try {
        garud::Lexer lexer(source);
        garud::Parser parser(lexer.tokenize());
        garud::Program program = parser.parseProgram();
        garud::checkProgram(program);
        compiled = true;
        if (checkOnly) return kOk;
        garud::runProgram(program, std::cin, std::cout);
        std::cout.flush();
        return kOk;
    } catch (const garud::Error& e) {
        std::cout.flush();
        std::cerr << garud::renderDiagnostic(e.diag, source, shown, garud::resolveColor(colorMode, stderr));
        return compiled ? kRuntimeError : kCompileError;
    }
}

// Deeply nested (but legal) programs need more stack than the default 8 MB.
int withBigStack(const std::function<int()>& fn) {
    struct Ctx { const std::function<int()>* fn; int result; } ctx{&fn, 0};
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    for (size_t mb : {512u, 128u, 32u}) {
        if (pthread_attr_setstacksize(&attr, mb << 20) != 0) continue;
        pthread_t th;
        if (pthread_create(&th, &attr, [](void* p) -> void* {
                auto* c = static_cast<Ctx*>(p);
                c->result = (*c->fn)();
                return nullptr;
            }, &ctx) == 0) {
            pthread_join(th, nullptr);
            pthread_attr_destroy(&attr);
            return ctx.result;
        }
    }
    pthread_attr_destroy(&attr);
    return fn();
}

}  // namespace

int main(int argc, char** argv) {
    bool checkOnly = false;
    bool wantCodes = false;
    std::string explainArg;
    bool wantExplain = false;
    garud::ColorMode colorMode = garud::ColorMode::Auto;
    std::string file;

    const auto parseColor = [&](const std::string& v) {
        if (v == "auto") colorMode = garud::ColorMode::Auto;
        else if (v == "always") colorMode = garud::ColorMode::Always;
        else if (v == "never") colorMode = garud::ColorMode::Never;
        else {
            std::cerr << "garud: --color expects auto, always or never, not `" << v << "`\n";
            return false;
        }
        return true;
    };

    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "-h" || a == "--help") { usage(std::cout); return kOk; }
        if (a == "-V" || a == "--version") { std::cout << kVersion << "\n"; return kOk; }
        if (a == "--check") { checkOnly = true; continue; }
        if (a == "--codes") { if (!wantExplain) wantCodes = true; continue; }
        if (a == "--explain") {
            if (i + 1 >= argc) { std::cerr << "garud: --explain needs an error code\n"; return kUsage; }
            const std::string code = argv[++i];
            if (!wantCodes && !wantExplain) { wantExplain = true; explainArg = code; }
            continue;
        }
        if (a == "--color") {
            if (i + 1 >= argc) { std::cerr << "garud: --color needs auto, always or never\n"; return kUsage; }
            if (!parseColor(argv[++i])) return kUsage;
            continue;
        }
        if (a.rfind("--color=", 0) == 0) {
            if (!parseColor(a.substr(8))) return kUsage;
            continue;
        }
        if (a.size() > 1 && a[0] == '-') { std::cerr << "garud: unknown option `" << a << "`\n"; usage(std::cerr); return kUsage; }
        if (!file.empty()) { std::cerr << "garud: more than one input file given\n"; return kUsage; }
        file = a;
    }

    if (wantCodes) {
        for (const auto& c : garud::allCodeInfos()) std::cout << c.code << "  " << c.title << "\n";
        return kOk;
    }
    if (wantExplain) return explain(explainArg, garud::resolveColor(colorMode, stdout));
    if (file.empty()) { usage(std::cerr); return kUsage; }
    return withBigStack([&] { return runFile(file, checkOnly, colorMode); });
}
