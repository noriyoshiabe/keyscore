#include "ViewInflater.h"

#include "Layout.h"
#include "View.h"

#include <memory>

std::shared_ptr<View> ViewInflater::inflate(std::shared_ptr<const Layout> layout)
{
    auto view = std::make_shared<RootView>();
    view->ctx = ctx;
    view->layout = layout;

    for (auto &child : layout->children) {
        auto childView = makeView(*child);
        childView->parent = view;
        view->children.push_back(childView);
    }

    return view;
}

std::shared_ptr<View> ViewInflater::makeView(const Layout &layout)
{
    std::shared_ptr<View> view;
    if (layout.is<PageLayout>()) {
        view = std::make_shared<PageView>();
    }
    else if (layout.is<SystemLayout>()) {
        view = std::make_shared<SystemView>();
    }
    else if (layout.is<MeasureLayout>() || layout.is<SystemHeaderLayout>() || layout.is<SystemCourtesyLayout>()) {
        view = std::make_shared<MeasureView>();
    }
    else if (layout.is<StaffLayout>()) {
        view = std::make_shared<StaffView>();
    }
    else {
        view = std::make_shared<ElementView>();
    }

    view->ctx = ctx;
    view->layout = layout.shared_from_this();

    for (auto &child : layout.children) {
        auto childView = makeView(*child);
        childView->parent = view;
        view->children.push_back(childView);
    }

    return view;
}
