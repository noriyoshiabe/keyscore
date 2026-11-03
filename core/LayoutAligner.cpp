#include "LayoutAligner.h"

#include "Layout.h"

#include <algorithm>
#include <memory>

void LayoutAligner::process(Layout &layout)
{
    for (auto &child : layout.children) {
        alignMeasure(child->as<MeasureLayout>());
    }
}

void LayoutAligner::alignMeasure(MeasureLayout &measureLayout)
{
    for (auto &staff : measureLayout.children) {
        for (auto &child : staff->children) {
            auto &element = child->as<ElementLayout>();
            auto key = element.alignmentKey();

            auto [it, inserted] = measureLayout.alignments.try_emplace(key);
            if (inserted) {
                it->second = std::make_shared<Alignment>();
                it->second->time = key.first;
                it->second->type = key.second;
            }

            auto &alignment = *it->second;
            alignment.width = std::max(alignment.width, element.minWidth());
            alignment.margin.left = std::max(alignment.margin.left, element.margin().left);
            alignment.margin.right = std::max(alignment.margin.right, element.margin().right);
            alignment.spring.left = std::max(alignment.spring.left, element.spring().left);
            alignment.spring.right = std::max(alignment.spring.right, element.spring().right);
            alignment.layouts.push_back(element.shared_from_this());
            element.alignment = it->second;
        }

        std::ranges::stable_sort(staff->children, {}, [](const std::shared_ptr<Layout> &l) { return l->alignment->key(); });
    }

    float x = 0;
    for (auto &[_, alignment] : measureLayout.alignments) {
        alignment->x = x + alignment->margin.left + alignment->spring.left;
        x = alignment->x + alignment->width + alignment->margin.right + alignment->spring.right;
    }
}
