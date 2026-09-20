#pragma once

#include "DrawContext.h"
#include "Responder.h"
#include "Type.h"

#include <memory>
#include <string>
#include <vector>

class View : public Responder {
public:
    virtual ~View() = default;

    std::weak_ptr<View> parent;
    std::vector<std::shared_ptr<View>> children;

    Rect frame;

    virtual std::string name() const;
    virtual std::string attributes() const;
    std::string description() const;

    virtual void measure() {}
    virtual void layout() {}
    virtual void draw(DrawContext &dc) {}
};
