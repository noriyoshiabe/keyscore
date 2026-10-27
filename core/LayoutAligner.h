#pragma once

#include "Layout.h"
#include "LayoutContext.h"
#include "Type.h"

#include <memory>

class LayoutAligner : public Layout::Visitor {
public:
    LayoutAligner(std::shared_ptr<LayoutContext> ctx)
        : ctx(ctx) {}

    std::shared_ptr<LayoutContext> ctx;

    void process(Layout &layout);

    void visit(MeasureLayout &layout) override;
    void visit(StaffLayout &layout) override;
    void visit(TimeSignatureLayout &layout) override;
    void visit(BarlineLayout &layout) override;
    void visit(ClefEventLayout &layout) override;
    void visit(NoteEventLayout &layout) override;
    void visit(NoteLayout &layout) override;

private:
    std::shared_ptr<Alignment> findOrCreateAlignment(Layout &layout, AlignmentKey &key);
    float calculateNoteWidth(Fraction time);
};
