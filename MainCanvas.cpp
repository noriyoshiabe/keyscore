#include "MainCanvas.h"

#include "PainterContext.h"
#include "QObjectAdapter.h"
#include "QtConverter.h"
#include "core/Event.h"

#include <memory>

MainCanvas::MainCanvas(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAntialiasing(true); 
    setAcceptedMouseButtons(Qt::AllButtons);
    setFocusPolicy(Qt::StrongFocus);
    setFocus(true);
}

void MainCanvas::connectObjectAdapter()
{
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
