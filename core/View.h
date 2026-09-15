#pragma once

#include "Responder.h"
#include "DrawContext.h"

#include <vector>

class Controller;

class View : public Responder {
public:
    virtual ~View() = default;

    std::weak_ptr<View> parent;
    std::weak_ptr<Controller> controller;
    std::vector<std::shared_ptr<View>> children;

    Rect rect;

    virtual void draw(DrawContext &dc);
    virtual void measure();
    virtual void layout();

    virtual std::string name() const;
    virtual std::string attributes() const;
    std::string description() const;
};
