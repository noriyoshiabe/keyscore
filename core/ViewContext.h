#pragma once

#include "Editor.h"

#include <memory>

class ViewContext {
public:
    std::shared_ptr<const Editor> editor;
};
