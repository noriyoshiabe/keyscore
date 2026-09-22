#pragma once

#include "Layout.h"
#include "View.h"
#include "ViewContext.h"

#include <memory>
#include <vector>

class ViewInflater : public Layout::Visitor {
public:
    std::shared_ptr<ViewContext> ctx;

    std::shared_ptr<View> inflate(Layout &layout);

    void visit(MeasureLayout &layout) override;
    void visit(StaffLayout &layout) override;
    void visit(TimeSignatureLayout &layout) override;
    void visit(BarlineLayout &layout) override;
    void visit(ClefEventLayout &layout) override;
    void visit(NoteEventLayout &layout) override;
    void visit(NoteLayout &layout) override;

private:
    std::shared_ptr<View> currentView;
    std::vector<std::shared_ptr<View>> currentViewStack;

    void pushCurrentView(std::shared_ptr<View> view);
    void popCurrentView();
};
