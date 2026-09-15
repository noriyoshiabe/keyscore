#pragma once

#include "View.h"
#include "ViewContext.h"

class RootView : public View {
public:
    std::shared_ptr<ViewContext> vc;

    void draw(DrawContext &dc) override;
    std::string name() const override;
};
