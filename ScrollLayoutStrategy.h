#pragma  once

#include "LayoutStrategy.h"

class ScrollLayoutStrategy : public LayoutStrategy {
    std::unique_ptr<Geometry> layout(Document &document, MusicFont &font) override;
};
