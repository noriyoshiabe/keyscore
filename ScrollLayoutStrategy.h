#pragma  once

#include "Document.h"
#include "LayoutStrategy.h"
#include "Blackboard.h"

class ScrollLayoutStrategy : public LayoutStrategy {
public:
    std::unique_ptr<Geometry> layout(Document &document, MusicFont &font) override;

private:
    Blackboard blackboard;
};
