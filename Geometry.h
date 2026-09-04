#pragma once

class Renderer;

class Geometry {
public:
    virtual ~Geometry() = default;
    virtual void accept(Renderer &renderer) = 0;
};
