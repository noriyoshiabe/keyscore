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

    virtual void draw(DrawContext &dc);
};
