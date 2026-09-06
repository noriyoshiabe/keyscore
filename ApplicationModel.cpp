#include "ApplicationModel.h"

ApplicationModel::ApplicationModel(std::shared_ptr<Document> document, std::shared_ptr<MusicFont> font) :
        document(document), font(font)
{
    editor = std::make_unique<Editor>();
    editor->document = this->document;
    layoutEngine = std::make_unique<LayoutEngine>();
    geometry = layoutEngine->layout(*this->document, *this->font);
}
