#pragma once

#include "Layout.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// Keeps the measure layouts of the last layout run, by a key of everything they are built from, for the next run.
// Measures with the same key, such as empty measures, each get their own layout, because a layout has one place in a system.
class MeasureLayoutCache {
public:
    // Takes out a layout that had `key` in the last run, or returns nullptr.
    std::shared_ptr<MeasureLayout> take(const std::string &key);
    // Keeps a layout used in this run for the next run.
    void keep(const std::string &key, std::shared_ptr<MeasureLayout> layout);
    // Drops the layouts of the last run that this run did not take.
    void endRun();

private:
    using Layouts = std::unordered_map<std::string, std::vector<std::shared_ptr<MeasureLayout>>>;

    Layouts last;
    Layouts current;
};
