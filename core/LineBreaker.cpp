#include "LineBreaker.h"

#include <cstddef>
#include <vector>

std::vector<int> LineBreaker::breakLines(const std::vector<Measure> &measures, float lineWidth)
{
    std::vector<int> starts;
    std::size_t start = 0;
    while (start < measures.size()) {
        starts.push_back(static_cast<int>(start));

        // The line holds the measures from `start` to before `end`.
        float x = measures[start].headerWidth + measures[start].widthAtLineStart;
        auto end = start + 1;
        while (end < measures.size() && x + measures[end].width <= lineWidth) {
            x += measures[end].width;
            ++end;
        }
        while (end < measures.size() && start + 1 < end && lineWidth < x + measures[end].courtesyWidth) {
            --end;
            x -= measures[end].width;
        }

        start = end;
    }
    return starts;
}
