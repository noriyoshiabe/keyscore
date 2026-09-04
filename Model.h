#pragma once

#include "Document.h"
#include "MusicFont.h"
#include "Editor.h"
#include "Geometry.h"

class ModelObserver {
public:
    virtual ~ModelObserver() = default;
    virtual void update() = 0;
};

class Model {
public:
    std::shared_ptr<Document> document;
    std::shared_ptr<MusicFont> font;
    std::unique_ptr<Editor> editor;
    std::unique_ptr<Geometry> geometry;

    void addObserver(std::shared_ptr<ModelObserver> observer);

private:
    std::vector<std::weak_ptr<ModelObserver>> observers;
    void notify();
};
