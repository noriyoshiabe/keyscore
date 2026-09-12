#include "MainCanvas.h"
#include "PainterContext.h"
#include "QObjectAdapter.h"
#include "core/Document.h"
#include "core/MusicFont.h"
#include "core/Controller.h"

// For now
static auto __objectAdapter = std::make_shared<QObjectAdapter>();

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

    controller = std::make_shared<Controller>(
            std::make_shared<Document>(std::move(document.value())),
            std::make_shared<MusicFont>(std::move(font.value())));

    __objectAdapter->controller = controller;
    controller->addObserver(__objectAdapter);

    objectAdapter = __objectAdapter.get();

    setAntialiasing(true); 
}

void MainCanvas::paint(QPainter *painter)
{
    painter->scale(10, -10);
    PainterContext ctx;
    ctx.painter = painter;
    controller->rootView->draw(ctx);
}
