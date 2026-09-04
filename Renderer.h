#pragma once

#include "RootGeometry.h"
#include "ScoreGeometry.h"

class Renderer {
public:
    virtual ~Renderer() = default;

    virtual void visit(RootGeometry &root) = 0;
    virtual void visit(ScoreGeometry &score) = 0;
};
