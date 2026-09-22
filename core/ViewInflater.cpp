#include "ViewInflater.h"

#include "Layout.h"
#include "View.h"

#include <memory>

std::shared_ptr<View> ViewInflater::inflate(Layout &layout)
{
    auto view = std::make_shared<RootView>();
    view->ctx = ctx;

    pushCurrentView(view);

    for (auto &child : layout.children) {
        child->accept(*this);
    }

    popCurrentView();

    return view;
}

void ViewInflater::visit(MeasureLayout &layout)
{
    auto view = std::make_shared<MeasureView>();
    view->parent = currentView;
    view->ctx = ctx;
    view->layout = layout.shared<MeasureLayout>();

    pushCurrentView(view);

    for (auto &child : layout.children) {
        child->accept(*this);
    }

    popCurrentView();

    currentView->children.push_back(view);
}

void ViewInflater::visit(StaffLayout &layout)
{
    auto view = std::make_shared<StaffView>();
    view->parent = currentView;
    view->ctx = ctx;
    view->layout = layout.shared<StaffLayout>();
    currentView->children.push_back(view);

    pushCurrentView(view);

    for (auto &child : layout.children) {
        child->accept(*this);
    }

    popCurrentView();
}

void ViewInflater::visit(TimeSignatureLayout &layout)
{
    auto view = std::make_shared<TimeSignatureView>();
    view->parent = currentView;
    view->ctx = ctx;
    view->layout = layout.shared<TimeSignatureLayout>();
    currentView->children.push_back(view);
}

void ViewInflater::visit(BarlineLayout &layout)
{
    auto view = std::make_shared<BarlineView>();
    view->parent = currentView;
    view->ctx = ctx;
    view->layout = layout.shared<BarlineLayout>();
    currentView->children.push_back(view);
}

void ViewInflater::visit(ClefEventLayout &layout)
{
    auto view = std::make_shared<ClefEventView>();
    view->parent = currentView;
    view->ctx = ctx;
    view->layout = layout.shared<ClefEventLayout>();
    currentView->children.push_back(view);
}

void ViewInflater::visit(NoteEventLayout &layout)
{
    auto view = std::make_shared<NoteEventView>();
    view->parent = currentView;
    view->ctx = ctx;
    view->layout = layout.shared<NoteEventLayout>();
    currentView->children.push_back(view);

    pushCurrentView(view);

    for (auto &child : layout.children) {
        child->accept(*this);
    }

    popCurrentView();
}

void ViewInflater::visit(NoteLayout &layout)
{
    auto view = std::make_shared<NoteView>();
    view->parent = currentView;
    view->ctx = ctx;
    view->layout = layout.shared<NoteLayout>();
    currentView->children.push_back(view);
}

void ViewInflater::pushCurrentView(std::shared_ptr<View> view)
{
    currentViewStack.push_back(currentView);
    currentView = view;
}

void ViewInflater::popCurrentView()
{
    currentView = currentViewStack.back();
    currentViewStack.pop_back();
}
