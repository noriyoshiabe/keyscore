#include "MainCanvas.h"

#include "PainterContext.h"
#include "QObjectAdapter.h"
#include "QtConverter.h"
#include "core/Controller.h"
#include "core/Document.h"
#include "core/Event.h"
#include "core/MusicFont.h"
#include "core/Util.h"

#include <format>
#include <memory>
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

    controller->document->addObserver(controller);
    controller->editor->addObserver(controller);

    __objectAdapter->controller = controller;
    controller->addObserver(__objectAdapter);

    objectAdapter = __objectAdapter.get();

    controller->window->controller = controller;
    controller->window->setWindowSize({800, 600}, 10);
    controller->window->layout();

    util::debugln("{}", controller->window->description());

    setAntialiasing(true); 
    setAcceptedMouseButtons(Qt::AllButtons);
    setFocusPolicy(Qt::StrongFocus);
    setFocus(true);

    connect(objectAdapter.get(), &QObjectAdapter::modelUpdated, this, [this]() {
        this->update(); 
    });
}

void MainCanvas::paint(QPainter *painter)
{
    auto ctx = PainterContext(painter);
    controller->window->draw(ctx);
}

void MainCanvas::mousePressEvent(QMouseEvent *event)
{
    controller->window->dispatchMouseDown(qtconv::mouseEvent(event, MouseEventType::Down));
}

void MainCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    controller->window->dispatchMouseUp(qtconv::mouseEvent(event, MouseEventType::Up));
}

void MainCanvas::keyPressEvent(QKeyEvent *event)
{
    controller->window->dispatchKeyDown(qtconv::keyEvent(event));
}
