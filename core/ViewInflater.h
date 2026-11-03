#pragma once

#include "Layout.h"
#include "View.h"
#include "ViewContext.h"

#include <memory>

class ViewInflater {
public:
    std::shared_ptr<ViewContext> ctx;

    std::shared_ptr<View> inflate(const Layout &layout);

private:
    std::shared_ptr<View> makeView(const Layout &layout);
};
