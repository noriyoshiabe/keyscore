#pragma once

class BoxGeometry;
class LineGeometry;
class GlyphGeometry;

class Renderer {
public:
    virtual ~Renderer() = default;

    virtual void visit(BoxGeometry &box) = 0;
    virtual void visit(LineGeometry &line) = 0;
    virtual void visit(GlyphGeometry &glyph) = 0;
};
