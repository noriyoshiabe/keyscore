#include "RootGeometry.h"
#include "Renderer.h"

void RootGeometry::accept(Renderer &renderer)
{
    renderer.visit(*this);
}
