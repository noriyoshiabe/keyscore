#include "MainCanvas.h"
#include "Document.h"
#include "MusicFont.h"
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

    auto appModel = std::make_shared<ApplicationModel>(document.value(), font.value());

    __representation->appModel = appModel;
    appModel->addObserver(__representation);

    representation = __representation.get();

    setAntialiasing(true); 
}

void MainCanvas::paint(QPainter *painter)
{
    painter->scale(10, -10);

    ScreenRenderer renderer(*painter, *representation->appModel->font);
    representation->appModel->geometry->accept(renderer);
}
