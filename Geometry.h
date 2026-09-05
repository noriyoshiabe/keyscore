#pragma once

#include "Renderer.h"

#include <vector>
#include <memory>

class Geometry {
public:
    virtual ~Geometry() = default;
    virtual void accept(Renderer &renderer) = 0;
};

class LeafGeometry : public Geometry {};

class CompositeGeometry : public Geometry {
public:
    std::vector<std::unique_ptr<Geometry>> children;
};


class RootGeometry : public CompositeGeometry {
public:
    void accept(Renderer &renderer) override {
        renderer.visit(*this);
    };
};

class StaffGeometry : public LeafGeometry {
public:
    void accept(Renderer &renderer) override {
        renderer.visit(*this);
    }
};
