#pragma once

#include "View.h"

class RootView : public View {
public:
    std::shared_ptr<const MusicFont> font;

    std::string name() const override;

    void draw(DrawContext &dc) override;
};
