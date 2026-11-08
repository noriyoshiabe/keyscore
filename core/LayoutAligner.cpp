#include "LayoutAligner.h"

#include "Layout.h"
#include "Type.h"

#include <algorithm>
#include <memory>
#include <unordered_map>

void LayoutAligner::process(ColumnsLayout &columnsLayout)
{
    // The width right of the origins, for each column.
    std::unordered_map<const Alignment *, float> trailings;

    for (auto &staff : columnsLayout.children) {
        for (auto &child : staff->children) {
            auto &element = child->as<ElementLayout>();
            auto key = element.alignmentKey();

            auto [it, inserted] = columnsLayout.alignments.try_emplace(key);
            if (inserted) {
                it->second = std::make_shared<Alignment>();
                it->second->time = key.first;
                it->second->type = key.second;
            }

            auto &alignment = *it->second;
            alignment.leading = std::max(alignment.leading, element.leftBearing());
            trailings[&alignment] = std::max(trailings[&alignment], element.bBox.width() - element.leftBearing());
            alignment.margin.left = std::max(alignment.margin.left, element.margin().left);
            alignment.margin.right = std::max(alignment.margin.right, element.margin().right);
            alignment.spring.left = std::max(alignment.spring.left, element.spring().left);
            alignment.spring.right = std::max(alignment.spring.right, element.spring().right);
            alignment.layouts.push_back(element.shared_from_this());
            element.alignment = it->second;
        }

        std::ranges::stable_sort(staff->children, {}, [](const std::shared_ptr<Layout> &l) { return l->alignment->key(); });
    }

    for (auto &[_, alignment] : columnsLayout.alignments) {
        alignment->width = alignment->leading + trailings[alignment.get()];
    }

    // Each element was measured with its origin at x = 0. The origins go to the leading of the column.
    for (auto &staff : columnsLayout.children) {
        for (auto &child : staff->children) {
            child->bBox += Point(child->alignment->leading, 0);
        }
    }

    columnsLayout.placeColumns(1);
}
