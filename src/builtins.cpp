#include "garud/builtins.hpp"

namespace garud {

const std::vector<std::string>& builtinNames() {
    static const std::vector<std::string> names = {"show", "write", "size", "append", "take", "read", "root", "magnitude"};
    return names;
}

std::optional<Builtin> findBuiltin(std::string_view name) {
    static const Builtin all[] = {Builtin::Show, Builtin::Write, Builtin::Size, Builtin::Append,
                                  Builtin::Take,   Builtin::Read,   Builtin::Root, Builtin::Magnitude};
    for (Builtin b : all)
        if (name == builtinName(b)) return b;
    return std::nullopt;
}

const char* builtinName(Builtin b) {
    switch (b) {
        case Builtin::Show: return "show";
        case Builtin::Write: return "write";
        case Builtin::Size: return "size";
        case Builtin::Append: return "append";
        case Builtin::Take: return "take";
        case Builtin::Read: return "read";
        case Builtin::Root: return "root";
        case Builtin::Magnitude: return "magnitude";
    }
    return "?";
}

bool isBuiltinTypeName(std::string_view name) {
    return name == "int" || name == "float" || name == "bool" || name == "string";
}

}  // namespace garud
