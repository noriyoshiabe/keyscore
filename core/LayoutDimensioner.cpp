#include "LayoutDimensioner.h"

#include "Layout.h"

void LayoutDimensioner::process(ColumnsLayout &columnsLayout)
{
    for (auto &staff : columnsLayout.children) {
        for (auto &element : staff->children) {
            element->as<ElementLayout>().measure();
        }
    }
}
