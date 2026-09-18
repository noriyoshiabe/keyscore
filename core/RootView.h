#pragma once

#include "View.h"

class RootView : public View {
public:
    std::shared_ptr<const MusicFont> font;

    void draw(DrawContext &dc) override;
    std::string name() const override;
};
