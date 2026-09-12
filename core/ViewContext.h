#pragma once

#include "Document.h"
#include "MusicFont.h"

struct Timeline {
};

class ViewContext {
public:
    std::shared_ptr<Document> document;
    std::shared_ptr<const MusicFont> font;

    Timeline timeline;
};
