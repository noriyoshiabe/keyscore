#pragma once

#include <vector>

// Breaks a row of measures into lines.
class LineBreaker {
public:
    struct Measure {
        float width;
        // The width when the measure starts a line, where the system header shows its key change.
        float widthAtLineStart;
        // The width of the system header when a line starts with this measure, with the indent before it.
        float headerWidth;
        // The width of the courtesy key signature at the end of a line before this measure, or 0 when it has no key change.
        float courtesyWidth = 0;
    };

    // Returns the index of the first measure of each line.
    // A line takes measures while they fit in `lineWidth`, and always takes at least one.
    // When the courtesy key signature at its end does not fit, the line gives up measures until it does.
    // An infinite `lineWidth` puts all measures in one line.
    static std::vector<int> breakLines(const std::vector<Measure> &measures, float lineWidth);
};
