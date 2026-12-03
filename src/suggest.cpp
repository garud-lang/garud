#include "garud/suggest.hpp"

#include <algorithm>

namespace garud {

namespace {
// Optimal string alignment distance: insert, delete, substitute, or swap two neighbours (one edit).
size_t editDistance(std::string_view a, std::string_view b) {
    std::vector<size_t> older(b.size() + 1), prev(b.size() + 1), cur(b.size() + 1);
    for (size_t j = 0; j <= b.size(); ++j) prev[j] = j;
    for (size_t i = 1; i <= a.size(); ++i) {
        cur[0] = i;
        for (size_t j = 1; j <= b.size(); ++j) {
            const size_t sub = prev[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1);
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, sub});
            if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1])
                cur[j] = std::min(cur[j], older[j - 2] + 1);
        }
        std::swap(older, prev);
        std::swap(prev, cur);
    }
    return prev[b.size()];
}
}  // namespace

std::optional<std::string> closestMatch(std::string_view name, const std::vector<std::string>& candidates) {
    const size_t limit = std::max<size_t>(1, name.size() / 3);
    std::optional<std::string> best;
    size_t bestDist = limit + 1;
    for (const auto& c : candidates) {
        if (c == name) continue;
        const size_t d = editDistance(name, c);
        if (d < bestDist) { bestDist = d; best = c; }
    }
    return best;
}

}  // namespace garud
