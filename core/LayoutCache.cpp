#include "LayoutCache.h"

#include "Layout.h"

#include <memory>
#include <string>
#include <utility>

std::shared_ptr<MeasureLayout> MeasureLayoutCache::take(const std::string &key)
{
    auto it = last.find(key);
    if (it == last.end() || it->second.empty()) {
        return nullptr;
    }

    auto layout = it->second.back();
    it->second.pop_back();
    return layout;
}

void MeasureLayoutCache::keep(const std::string &key, std::shared_ptr<MeasureLayout> layout)
{
    current[key].push_back(std::move(layout));
}

void MeasureLayoutCache::endRun()
{
    last = std::move(current);
    current.clear();
}
