#include "ApplicationModel.h"

ApplicationModel::ApplicationModel(Document &document, MusicFont &font) :
        document(std::make_shared<Document>(document)), font(std::make_shared<MusicFont>(font))
{
    editor = std::make_unique<Editor>();
    editor->document = this->document;
    layoutEngine = std::make_unique<LayoutEngine>();
    geometry = layoutEngine->layout(*this->document, *this->font);
}
