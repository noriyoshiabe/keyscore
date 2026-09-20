#pragma once

#include "Layout.h"
#include "LayoutContext.h"

#include <memory>

class LayoutDimensioner : public Layout::Visitor {
public:
    LayoutDimensioner(std::shared_ptr<LayoutContext> ctx) : ctx(ctx) {}

    std::shared_ptr<LayoutContext> ctx;
    MeasureLayout *currentMeasure;

    void process(Layout &layout);

    void visit(MeasureLayout &layout) override;
    void visit(StaffLayout &layout) override;
    void visit(TimeSignatureLayout &layout) override;
    void visit(BarlineLayout &layout) override;
    void visit(ClefEventLayout &layout) override;
    void visit(NoteEventLayout &layout) override;
    void visit(NoteLayout &layout) override;
};
