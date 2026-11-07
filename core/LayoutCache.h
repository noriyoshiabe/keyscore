#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// Keeps the layouts of the last layout run, by a key of everything they are built from, for the next run.
// Layouts with the same key, such as empty measures, each get their own object, because a layout has one place in its parent.
template <typename T>
class LayoutCache {
public:
    // Takes out a layout that had `key` in the last run, or returns nullptr.
    // Layouts with the same key come out in the order they were kept, so each goes back to the same place.
    std::shared_ptr<T> take(const std::string &key)
    {
        auto it = last.find(key);
        if (it == last.end() || it->second.next == it->second.layouts.size()) {
            return nullptr;
        }
        return std::move(it->second.layouts[it->second.next++]);
    }

    // Keeps a layout used in this run for the next run.
    void keep(const std::string &key, std::shared_ptr<T> layout)
    {
        current[key].layouts.push_back(std::move(layout));
    }

    // Drops the layouts of the last run that this run did not take.
    void endRun()
    {
        last = std::move(current);
        current.clear();
    }

private:
    struct Entry {
        std::vector<std::shared_ptr<T>> layouts;
        // The first layout that has not been taken.
        std::size_t next = 0;
    };

    std::unordered_map<std::string, Entry> last;
    std::unordered_map<std::string, Entry> current;
};
