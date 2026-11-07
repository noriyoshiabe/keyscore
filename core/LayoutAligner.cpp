#include "LayoutAligner.h"

#include "Layout.h"

#include <algorithm>
#include <memory>
#include <ranges>

void LayoutAligner::process(ColumnsLayout &columnsLayout)
{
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
            alignment.width = std::max(alignment.width, element.bBox.width());
            alignment.margin.left = std::max(alignment.margin.left, element.margin().left);
            alignment.margin.right = std::max(alignment.margin.right, element.margin().right);
            alignment.spring.left = std::max(alignment.spring.left, element.spring().left);
            alignment.spring.right = std::max(alignment.spring.right, element.spring().right);
            alignment.layouts.push_back(element.shared_from_this());
            element.alignment = it->second;
        }

        std::ranges::stable_sort(staff->children, {}, [](const std::shared_ptr<Layout> &l) { return l->alignment->key(); });
    }

    columnsLayout.placeColumns(1);
}
