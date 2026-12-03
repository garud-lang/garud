#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace garud {

enum class Builtin { Show, Write, Size, Append, Take, Read, Root, Magnitude };

std::optional<Builtin> findBuiltin(std::string_view name);
const char* builtinName(Builtin b);
const std::vector<std::string>& builtinNames();
bool isBuiltinTypeName(std::string_view name);  // int, float, bool, string

}  // namespace garud
