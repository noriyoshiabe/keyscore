#include "MainCanvas.h"
#include "Document.h"
#include "MusicFont.h"
#include "Editor.h"
#include "Geometry.h"
#include "LayoutEngine.h"
#include "ScreenRenderer.h"

#include <format>
#include <print>

// For now
static auto __representation = std::make_shared<Representation>();

MainCanvas::MainCanvas(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    auto document = Document::load("./HelloWorld.mnx");
    if (!document) {
        throw std::format("Document::load() failed.: {}", document.error());
    }

    auto font = MusicFont::load("./Bravura.otf", "./Bravura.json");
    if (!font) {
        throw std::format("MusicFont::load() failed.: {}", font.error());
    }

    std::println(stderr, "{}", document.value().dump());

    auto application = std::make_shared<Application>();
    application->document = std::make_shared<Document>(std::move(document.value()));
    application->font = std::make_shared<MusicFont>(std::move(font.value()));
    application->editor = std::make_unique<Editor>();
    application->editor->document = application->document;
    application->layoutEngine = std::make_unique<LayoutEngine>();
    application->geometry = application->layoutEngine->layout(*document);

    __representation->application = application;
    application->addObserver(__representation);

    representation = __representation.get();

    setAntialiasing(true); 
}

void MainCanvas::paint(QPainter *painter)
{
    ScreenRenderer renderer(*painter, *representation->application->font);
    representation->application->geometry->accept(renderer);
}
