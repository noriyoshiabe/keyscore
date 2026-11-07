#include "LayoutDimensioner.h"

#include "Layout.h"

void LayoutDimensioner::process(MeasureLayout &measureLayout)
{
    for (auto &staff : measureLayout.children) {
        for (auto &element : staff->children) {
            element->as<ElementLayout>().measure();
        }
    }
}
