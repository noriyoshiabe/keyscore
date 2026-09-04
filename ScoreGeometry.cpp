#include "ScoreGeometry.h"
#include "Renderer.h"

void ScoreGeometry::accept(Renderer &renderer)
{
    renderer.visit(*this);
}
