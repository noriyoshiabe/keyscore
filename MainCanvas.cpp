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

void MainCanvas::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);

    // The window is created before the controller is set, and DocumentManager gives the first size.
    if (!controller || newGeometry.size() == oldGeometry.size()) {
        return;
    }

    controller->window->setWindowSize(qtconv::size(newGeometry.size()));
    controller->window->layout();
    update();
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
