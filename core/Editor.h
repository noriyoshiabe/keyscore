#pragma once

#include "Document.h"

#include <memory>

class Editor {
public:
    std::shared_ptr<Document> document;
};
