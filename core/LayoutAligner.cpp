#include "LayoutAligner.h"

#include "Layout.h"
#include "LayoutContext.h"

#include <algorithm>
#include <memory>
#include <ranges>

LayoutAligner::LayoutAligner(std::shared_ptr<LayoutContext> ctx) : ctx(ctx)
{
}

void LayoutAligner::process(Layout &layout)
{
    for (auto &child : layout.children) {
        child->accept(*this);
    }
}

void LayoutAligner::visit(MeasureLayout &layout)
{
    currentMeasure = &layout;

    for (auto &child : layout.children) {
        child->accept(*this);
    }

    for (auto &[_, alignment] : currentMeasure->alignments) {
        auto widths = alignment.elements | std::views::transform(&Layout::minWidth);
        alignment.width = std::ranges::max(widths);
    }

    float x = 0;
    for (auto &[_, alignment] : currentMeasure->alignments) {
        alignment.x = x + alignment.spring.left;
        x += alignment.width + alignment.spring.right;
    }

    currentMeasure->width = x;
}

void LayoutAligner::visit(StaffLayout &layout)
{
    for (auto &child : layout.children) {
        child->accept(*this);
    }

    std::sort(layout.children.begin(), layout.children.end(), [](const std::shared_ptr<Layout> &a, const std::shared_ptr<Layout> &b) {
        return a->alignment->key() < b->alignment->key(); 
    });
}

void LayoutAligner::visit(TimeSignatureLayout &layout)
{
    auto key = AlignmentKey(layout.timeSignature->time, AlignmentType::TimeSignature);

    auto &alignment = currentMeasure->alignments[key];
    alignment.time = key.first;
    alignment.type = key.second;
    alignment.elements.push_back(&layout);

    layout.alignment = &alignment;
}

void LayoutAligner::visit(BarlineLayout &layout)
{
    auto measureNumber = ctx->document->timeTable.measureForTime(layout.barline->time);
    auto time = ctx->document->timeTable.timeForMeasure(measureNumber + 1);

    auto key = AlignmentKey(time, AlignmentType::Barline);

    auto &alignment = currentMeasure->alignments[key];
    alignment.time = key.first;
    alignment.type = key.second;
    alignment.elements.push_back(&layout);

    layout.alignment = &alignment;
}

void LayoutAligner::visit(ClefEventLayout &layout)
{
    auto key = AlignmentKey(layout.clefEvent->time, AlignmentType::ClefEvent);

    auto &alignment = currentMeasure->alignments[key];
    alignment.time = key.first;
    alignment.type = key.second;
    alignment.elements.push_back(&layout);

    layout.alignment = &alignment;
}

void LayoutAligner::visit(NoteEventLayout &layout)
{
    auto key = AlignmentKey(layout.noteEvent->time, AlignmentType::NoteEvent);

    auto &alignment = currentMeasure->alignments[key];
    alignment.time = key.first;
    alignment.type = key.second;
    alignment.elements.push_back(&layout);

    layout.alignment = &alignment;
}

void LayoutAligner::visit(NoteLayout &layout)
{
}
