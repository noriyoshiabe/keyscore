#include "MainCanvas.h"

#include "PainterContext.h"
#include "QObjectAdapter.h"
#include "core/Controller.h"
#include "core/Document.h"
#include "core/MusicFont.h"

#include <cstdio>
#include <format>
#include <memory>
#include <print>
#include <utility>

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

    controller->window->setWindowSize({800, 600}, 10);
    controller->window->layout();

    std::println(stderr, "{}", controller->window->description());
}

void MainCanvas::paint(QPainter *painter)
{
    PainterContext ctx;
    ctx.painter = painter;
    controller->window->draw(ctx);
}
