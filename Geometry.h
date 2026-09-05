#pragma once

#include "MusicFont.h"
#include "Renderer.h"
#include "Type.h"

#include <vector>
#include <variant>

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

struct LineElement {
    Point start;
    Point end;
    float thickness;
};

struct GlyphElement {
    Point point;
    GlyphID glyphID;
};

using RenderElement = std::variant<LineElement, GlyphElement>;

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

    std::vector<RenderElement> elements;
};
