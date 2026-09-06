#include "MainCanvas.h"
#include "Document.h"
#include "MusicFont.h"
#include "Renderer.h"

#include <format>

// For now
static auto __representation = std::make_shared<Representation>();

MainCanvas::MainCanvas(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    auto font = MusicFont::load("./Bravura.otf", "./Bravura.json");
    if (!font) {
        throw std::format("MusicFont::load() failed.: {}", font.error());
    }

    auto document = Document::fromFile("./HelloWorld.mnx");
    if (!document) {
        throw std::format("Document::fromMNX() failed.: {}", document.error());
    }

    auto appModel = std::make_shared<ApplicationModel>(
            std::make_shared<Document>(std::move(document.value())),
            std::make_shared<MusicFont>(std::move(font.value())));

    __representation->appModel = appModel;
    appModel->addObserver(__representation);

    representation = __representation.get();

    setAntialiasing(true); 
}

void MainCanvas::paint(QPainter *painter)
{
    painter->scale(10, -10);

    Renderer renderer(*painter, *representation->appModel->font);
    renderer.render(*representation->appModel->geometry);
}
