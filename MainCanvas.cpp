#include "MainCanvas.h"
#include "MNX.h"
#include "Document.h"
#include "MusicFont.h"
#include "Renderer.h"

#include <format>
#include <print>

// For now
static auto __representation = std::make_shared<Representation>();

MainCanvas::MainCanvas(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    auto mnx = MNX::load("./HelloWorld.mnx");
    if (!mnx) {
        throw std::format("MNX::load() failed.: {}", mnx.error());
    }

    auto font = MusicFont::load("./Bravura.otf", "./Bravura.json");
    if (!font) {
        throw std::format("MusicFont::load() failed.: {}", font.error());
    }

    std::println(stderr, "{}", mnx.value().dump());

    auto document = Document::fromMNX(mnx.value());
    auto appModel = std::make_shared<ApplicationModel>(document, font.value());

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
