#pragma once

#include "MusicFont.h"
#include "Renderer.h"
#include "Type.h"

#include <vector>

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

class BoxGeometry : public CompositeGeometry {
public:
    void accept(Renderer &renderer) override {
        renderer.visit(*this);
    };

    BoxGeometry(Point origin) : origin(origin) {}

    Point origin;
};

class LineGeometry : public LeafGeometry {
public:
    void accept(Renderer &renderer) override {
        renderer.visit(*this);
    };

    LineGeometry(Point start, Point end, float thickness) : start(start), end(end), thickness(thickness) {}

    Point start;
    Point end;
    float thickness;
};

class GlyphGeometry : public LeafGeometry {
public:
    void accept(Renderer &renderer) override {
        renderer.visit(*this);
    };

    GlyphGeometry(Point origin, GlyphID glyphID) : origin(origin), glyphID(glyphID) {}

    Point origin;
    GlyphID glyphID;
};
