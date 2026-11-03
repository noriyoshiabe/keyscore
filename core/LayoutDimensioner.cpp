#include "LayoutDimensioner.h"

#include "Layout.h"

void LayoutDimensioner::process(Layout &layout)
{
    for (auto &measure : layout.children) {
        for (auto &staff : measure->children) {
            for (auto &element : staff->children) {
                element->as<ElementLayout>().measure();
            }
        }
    }
}
