#include "MainCanvas.h"

#include "PainterContext.h"
#include "QObjectAdapter.h"
#include "QtConverter.h"
#include "core/Event.h"

#include <QString>
#include <QtLogging>

#include <exception>
#include <functional>
#include <memory>

namespace {

// An exception that reaches the Qt event loop ends the app and closes every window.
// So each entry point from Qt logs the error and keeps going. See docs/decisions/0003-error-handling.md.
void guard(const char *where, const std::function<void()> &func)
{
    try {
        func();
    }
    catch (const std::exception &e) {
        qCritical("%s failed: %s", where, e.what());
    }
}

}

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
        emit statusChanged();
    });
    connect(objectAdapter.get(), &QObjectAdapter::documentUpdated, this, [this]() {
        guard("Layout", [&] { this->controller->window->layout(); });
        this->update();
    });
    connect(objectAdapter.get(), &QObjectAdapter::editorUpdated, this, [this]() {
        this->update();
        emit statusChanged();
    });
    emit statusChanged();
}

QString MainCanvas::status() const
{
    QString text;
    // QML reads the property before DocumentManager sets the controller.
    if (controller) {
        guard("Status", [&] { text = QString::fromStdString(controller->statusText()); });
    }
    return text;
}

void MainCanvas::paint(QPainter *painter)
{
    guard("Drawing", [&] {
        auto ctx = PainterContext(painter);
        controller->window->draw(ctx);
    });
}

void MainCanvas::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);

    // The window is created before the controller is set, and DocumentManager gives the first size.
    if (!controller || newGeometry.size() == oldGeometry.size()) {
        return;
    }

    guard("Layout", [&] {
        controller->window->setWindowSize(qtconv::size(newGeometry.size()));
        controller->window->layout();
    });
    update();
}

void MainCanvas::mousePressEvent(QMouseEvent *event)
{
    guard("Mouse input", [&] { controller->window->dispatchMouseDown(qtconv::mouseEvent(event, MouseEventType::Down)); });
}

void MainCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    guard("Mouse input", [&] { controller->window->dispatchMouseUp(qtconv::mouseEvent(event, MouseEventType::Up)); });
}

void MainCanvas::keyPressEvent(QKeyEvent *event)
{
    guard("Key input", [&] { controller->window->dispatchKeyEvent(qtconv::keyEvent(event, KeyEventType::Down)); });
}

void MainCanvas::keyReleaseEvent(QKeyEvent *event)
{
    guard("Key input", [&] { controller->window->dispatchKeyEvent(qtconv::keyEvent(event, KeyEventType::Up)); });
}

// The key-up events of keys held when the focus leaves never arrive.
void MainCanvas::focusOutEvent(QFocusEvent *event)
{
    QQuickPaintedItem::focusOutEvent(event);
    guard("Key input", [&] { controller->releaseAllKeys(); });
}
