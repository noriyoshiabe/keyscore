#include "LineBreaker.h"

#include <cstddef>
#include <vector>

std::vector<int> LineBreaker::breakLines(const std::vector<Measure> &measures, float lineWidth)
{
    std::vector<int> starts;
    float x = 0;
    for (std::size_t i = 0; i < measures.size(); ++i) {
        auto &measure = measures[i];
        if (starts.empty() || lineWidth < x + measure.width) {
            starts.push_back(static_cast<int>(i));
            x = measure.headerWidth + measure.widthAtLineStart;
            continue;
        }
        x += measure.width;
    }
    return starts;
}
