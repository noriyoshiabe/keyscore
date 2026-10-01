#pragma once

#include "Document.h"
#include "Editor.h"
#include "State.h"

#include <memory>

class ViewContext {
public:
    std::shared_ptr<const Document> document;
    std::shared_ptr<const Editor> editor;
    std::shared_ptr<const State> state;
};
