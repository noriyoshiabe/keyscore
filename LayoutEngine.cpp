#include "LayoutEngine.h"
#include <memory>

std::unique_ptr<Geometry> LayoutEngine::layout(Document &document)
{
    RootGeometry root;
    StaffGeometry staff;
    root.children.push_back(std::make_unique<StaffGeometry>(std::move(staff)));
    return std::make_unique<RootGeometry>(std::move(root));
}
