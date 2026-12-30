#include "LayoutAligner.h"

#include "Layout.h"
#include "Type.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <memory>
#include <numbers>
#include <optional>
#include <unordered_map>

namespace {

// The distance from a note to the next one, from notehead to notehead.
// Each doubling of the duration multiplies it by the golden ratio.
// See docs/decisions/0074-golden-ratio-spacing.md.
float distanceAfter(Fraction duration)
{
    constexpr float DistanceAfter16th = 1.9;
    return DistanceAfter16th * std::pow(std::numbers::phi_v<float>, std::log2(duration.toFloat() * 16));
}

// The shortest of the notes and rests that last over `time`, on any staff.
std::optional<Fraction> shortestLengthAt(const ColumnsLayout &columnsLayout, Fraction time)
{
    std::optional<Fraction> shortest;
    for (auto &staff : columnsLayout.children) {
        for (auto &child : staff->children) {
            auto &element = child->as<ElementLayout>();
            auto start = element.alignmentKey().first;
            auto length = element.length();
            if (start <= time && time < start + length && (!shortest || length < *shortest)) {
                shortest = length;
            }
        }
    }
    return shortest;
}

// The spring of a column of notes is what is left of the distance to the next column after all that has a fixed width:
// the noteheads with their dots and flags, the right margin, and the accidentals of the next column.
// So these widen the distance only when they do not fit in it.
void setSprings(ColumnsLayout &columnsLayout)
{
    auto &alignments = columnsLayout.alignments;
    for (auto it = alignments.begin(); it != alignments.end(); ++it) {
        auto &alignment = *it->second;
        auto next = std::next(it);
        if (alignment.type != AlignmentType::NoteEvent || next == alignments.end()) {
            continue;
        }
        auto shortest = shortestLengthAt(columnsLayout, alignment.time);
        if (!shortest) {
            continue;
        }

        // A column can come before the shortest note ends, as with a triplet against eighths. It gets its share of the distance.
        auto untilNext = next->second->time - alignment.time;
        auto distance = untilNext < *shortest ? distanceAfter(*shortest) * (untilNext / *shortest).toFloat() : distanceAfter(untilNext);
        alignment.spring = std::max(0.0f, distance - (alignment.width - alignment.leading) - alignment.margin.right - next->second->leading);
    }
}

}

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

    setSprings(columnsLayout);
    columnsLayout.placeColumns(1);
}
