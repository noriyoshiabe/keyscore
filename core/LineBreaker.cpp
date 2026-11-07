#include "LineBreaker.h"

#include <cstddef>
#include <vector>

std::vector<int> LineBreaker::breakLines(const std::vector<float> &measureWidths, const std::vector<float> &headerWidths, float lineWidth)
{
    std::vector<int> starts;
    float x = 0;
    for (std::size_t i = 0; i < measureWidths.size(); ++i) {
        if (starts.empty() || lineWidth < x + measureWidths[i]) {
            starts.push_back(static_cast<int>(i));
            x = headerWidths[i];
        }
        x += measureWidths[i];
    }
    return starts;
}
