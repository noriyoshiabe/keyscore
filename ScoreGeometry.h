#pragma once

#include "Geometry.h"

class ScoreGeometry : public Geometry {
public:
    void accept(Renderer &renderer) override;
};
