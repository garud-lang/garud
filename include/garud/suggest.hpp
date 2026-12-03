#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace garud {

// Returns the candidate most similar to `name` (for "did you mean ...?" help),
// or nothing if none is close enough.
std::optional<std::string> closestMatch(std::string_view name, const std::vector<std::string>& candidates);

}  // namespace garud
