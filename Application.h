#pragma once

#include "Document.h"
#include "MusicFont.h"
#include "Editor.h"
#include "Geometry.h"
#include "LayoutEngine.h"
#include "Observer.h"

class Application : public Subject {
public:
    std::shared_ptr<Document> document;
    std::shared_ptr<MusicFont> font;
    std::unique_ptr<Editor> editor;
    std::unique_ptr<Geometry> geometry;
    std::unique_ptr<LayoutEngine> layoutEngine;
};
