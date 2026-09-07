#include "ApplicationModel.h"
#include "ScrollLayoutStrategy.h"

ApplicationModel::ApplicationModel(std::shared_ptr<Document> document, std::shared_ptr<MusicFont> font) :
        document(document), font(font)
{
    editor = std::make_unique<Editor>();
    editor->document = this->document;
    layoutStrategy = std::make_unique<ScrollLayoutStrategy>();
    geometry = layoutStrategy->layout(*this->document, *this->font);
}
