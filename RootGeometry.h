#pragma once

#include "Geometry.h"
#include <vector>
#include <memory>

class RootGeometry : public Geometry {
public:
    void accept(Renderer &renderer) override;

    std::vector<std::unique_ptr<Geometry>> scores;
};
