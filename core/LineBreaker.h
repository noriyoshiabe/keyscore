#pragma once

#include <vector>

// Breaks a row of measures into lines.
class LineBreaker {
public:
    // `headerWidths[i]` is the width of the system header when a line starts with measure i.
    // Returns the index of the first measure of each line.
    // A line takes measures while they fit in `lineWidth`, and always takes at least one.
    // An infinite `lineWidth` puts all measures in one line.
    static std::vector<int> breakLines(const std::vector<float> &measureWidths, const std::vector<float> &headerWidths, float lineWidth);
};
