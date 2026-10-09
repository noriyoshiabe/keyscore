#include "LayoutAligner.h"

#include "Layout.h"
#include "Type.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <ranges>

constexpr float DefaultMargin = 0.5;
constexpr float DefaultNoteSpacing = 4;
constexpr float SpacingFactor = 0.6;

void LayoutAligner::process(Layout &layout)
{
    for (auto &child : layout.children) {
        child->accept(*this);
    }
}

void LayoutAligner::visit(MeasureLayout &layout)
{
    for (auto &child : layout.children) {
        child->accept(*this);
    }

    for (auto &[_, alignment] : layout.alignments) {
        auto widths = alignment->layouts
            | std::views::filter([](const std::weak_ptr<const Layout> &l) { return !l.expired(); })
            | std::views::transform([](const std::weak_ptr<const Layout> &l) { return l.lock()->minWidth(); });
        alignment->width = std::ranges::max(widths);
    }

    float x = 0;
    for (auto &[_, alignment] : layout.alignments) {
        alignment->x = x + alignment->margin.left + alignment->spring.left;
        x = alignment->x + alignment->width + alignment->margin.right + alignment->spring.right;
    }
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
    auto alignment = findOrCreateAlignment(layout, key);
    alignment->margin.left = DefaultMargin;
    alignment->margin.right = DefaultMargin;
    alignment->layouts.push_back(layout.shared_from_this());
    layout.alignment = alignment;
}

void LayoutAligner::visit(BarlineLayout &layout)
{
    auto measureNumber = ctx->document->timeTable.measureForTime(layout.barline->time);
    auto time = ctx->document->timeTable.timeForMeasure(measureNumber + 1);

    auto key = AlignmentKey(time, AlignmentType::Barline);
    auto alignment = findOrCreateAlignment(layout, key);
    alignment->margin.left = DefaultMargin;
    alignment->margin.right = DefaultMargin;
    alignment->layouts.push_back(layout.shared_from_this());
    layout.alignment = alignment;
}

void LayoutAligner::visit(ClefEventLayout &layout)
{
    auto key = AlignmentKey(layout.clefEvent->time, AlignmentType::ClefEvent);
    auto alignment = findOrCreateAlignment(layout, key);
    alignment->margin.left = DefaultMargin;
    alignment->margin.right = DefaultMargin;
    alignment->layouts.push_back(layout.shared_from_this());
    layout.alignment = alignment;
}

void LayoutAligner::visit(NoteEventLayout &layout)
{
    auto key = AlignmentKey(layout.noteEvent->time, AlignmentType::NoteEvent);
    auto alignment = findOrCreateAlignment(layout, key);

    if (ctx->document->timeTable.timeInMeasure(layout.noteEvent->time) == Fraction::zero()) {
        alignment->margin.left = DefaultMargin * 2;
    }
    alignment->spring.right = std::max(alignment->spring.right, calculateNoteWidth(layout.noteEvent->duration.time));

    alignment->layouts.push_back(layout.shared_from_this());
    layout.alignment = alignment;
}

void LayoutAligner::visit(NoteLayout &layout)
{
}

std::shared_ptr<Alignment> LayoutAligner::findOrCreateAlignment(Layout &layout, AlignmentKey &key)
{
    auto [it, inserted] = layout.findAncestor<MeasureLayout>()->alignments.try_emplace(key);
    if (inserted) {
        it->second = std::make_shared<Alignment>();
        it->second->time = key.first;
        it->second->type = key.second;
    }
    return it->second;
}

float LayoutAligner::calculateNoteWidth(Fraction time)
{
    return DefaultNoteSpacing * std::pow(time.toFloat(), SpacingFactor);
}
