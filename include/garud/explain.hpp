#pragma once

#include <string_view>
#include <vector>

namespace garud {

struct CodeInfo {
    const char* code;
    const char* title;
    const char* text;  // long explanation with examples
};

// Looks up the long explanation of an error code such as "E0401".
const CodeInfo* findCodeInfo(std::string_view code);
const std::vector<CodeInfo>& allCodeInfos();

}  // namespace garud
