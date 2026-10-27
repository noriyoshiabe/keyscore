#include "MainCanvas.h"

#include "PainterContext.h"
#include "QObjectAdapter.h"
#include "QtConverter.h"
#include "core/Event.h"

#include <memory>

MainCanvas::MainCanvas(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setAcceptedMouseButtons(Qt::AllButtons);
    setFocusPolicy(Qt::StrongFocus);
    setFocus(true);
}

void MainCanvas::connectObjectAdapter()
{
    controller->addObserver(objectAdapter);
    controller->document->addObserver(objectAdapter);
    controller->editor->addObserver(objectAdapter);

    connect(objectAdapter.get(), &QObjectAdapter::controllerUpdated, this, [this]() {
        this->update();
    });
    connect(objectAdapter.get(), &QObjectAdapter::documentUpdated, this, [this]() {
        this->controller->window->layout();
        this->update();
    });
    connect(objectAdapter.get(), &QObjectAdapter::editorUpdated, this, [this]() {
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
