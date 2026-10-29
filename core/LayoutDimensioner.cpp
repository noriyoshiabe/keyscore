#include "LayoutDimensioner.h"
#include "Layout.h"
#include "Type.h"

#include <algorithm>
#include <functional>
#include <ranges>

void LayoutDimensioner::process(Layout &layout)
{
    for (auto &child : layout.children) {
        child->accept(*this);
    }
}

void LayoutDimensioner::visit(MeasureLayout &layout)
{
    layout.bBox.SW.x = 0;
    layout.bBox.NE.x = layout.minWidth();

    for (auto &child : layout.children) {
        child->accept(*this);
    }

    auto minYs = layout.children | std::views::transform([](auto &l) { return l->bBox.SW.y; });
    auto maxYs = layout.children | std::views::transform([](auto &l) { return l->bBox.NE.y; });

    layout.bBox.SW.y = std::ranges::min(minYs);
    layout.bBox.NE.y = std::ranges::max(maxYs);
}

void LayoutDimensioner::visit(StaffLayout &layout)
{
    for (auto &child : layout.children) {
        child->accept(*this);
    }

    auto minYs = layout.children | std::views::transform([](auto &l) { return l->bBox.SW.y; });
    auto maxYs = layout.children | std::views::transform([](auto &l) { return l->bBox.NE.y; });

    layout.bBox.SW.x = 0;
    layout.bBox.SW.y = std::ranges::min(minYs);
    layout.bBox.NE.x = layout.findAncestor<MeasureLayout>()->minWidth();
    layout.bBox.NE.y = std::ranges::max(maxYs);
}

void LayoutDimensioner::visit(TimeSignatureLayout &layout)
{
    layout.bBox = (layout.glyphCount.bBox + Point(0, 2) | layout.glyphUnit.bBox) + Point(layout.alignment->x, 0);
}

void LayoutDimensioner::visit(BarlineLayout &layout)
{
    layout.bBox = {{layout.alignment->x, -1}, {layout.alignment->x + layout.minWidth(), 3}};
}

void LayoutDimensioner::visit(ClefEventLayout &layout)
{
    layout.bBox = layout.glyph.bBox + Point(layout.alignment->x, ctx->yForStaffPosition(layout.clefEvent->staffPosition));
}

void LayoutDimensioner::visit(NoteEventLayout &layout)
{
    for (auto &child : layout.children) {
        child->accept(*this);
    }

    auto bBoxes = layout.children | std::views::transform([](const auto &child) { return child->bBox; });
    layout.bBox = std::ranges::fold_left(bBoxes, BBox{}, std::bit_or<BBox>{}) + Point(layout.alignment->x, 0);
}

void LayoutDimensioner::visit(NoteLayout &layout)
{
    layout.bBox = layout.glyph.bBox + Point(0, ctx->yForStaffPosition(layout.staffPosition));
}
