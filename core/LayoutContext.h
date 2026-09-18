#pragma once

#include "Document.h"
#include "MusicFont.h"

class LayoutContext {
public:
    std::shared_ptr<Document> document;
    std::shared_ptr<const MusicFont> font;
};
