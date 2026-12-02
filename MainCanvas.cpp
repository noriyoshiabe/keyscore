#include "MainCanvas.h"

#include "PainterContext.h"
#include "QObjectAdapter.h"
#include "QtConverter.h"
#include "core/Action.h"
#include "core/Event.h"
#include "core/Responder.h"

#include <QFileInfo>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QString>
#include <QStyleHints>
#include <QUrl>
#include <QtLogging>

#include <cmath>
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

std::function<void(Responder &, const Action &)> CanvasResponder::respondsTo(const Action &action)
{
    void (MainCanvas::*signal)() = nullptr;
    switch (action) {
    case ActionNewDocument:
        signal = &MainCanvas::newDocumentRequested;
        break;
    case ActionOpen:
        signal = &MainCanvas::openRequested;
        break;
    case ActionSave:
        signal = &MainCanvas::saveRequested;
        break;
    case ActionSaveAs:
        signal = &MainCanvas::saveAsRequested;
        break;
    case ActionClose:
        signal = &MainCanvas::closeRequested;
        break;
    default:
        return nullptr;
    }

    return [canvas = canvas, signal](Responder &, const Action &) {
        if (canvas) {
            emit(canvas->*signal)();
        }
    };
}

MainCanvas::MainCanvas(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setAcceptedMouseButtons(Qt::AllButtons);
    setFocusPolicy(Qt::StrongFocus);
    setFocus(true);
}

void MainCanvas::connectController()
{
    responder = std::make_shared<CanvasResponder>(this);
    controller->appResponder = responder;

    controller->addObserver(objectAdapter);
    controller->document->addObserver(objectAdapter);
    controller->editor->addObserver(objectAdapter);

    connect(objectAdapter.get(), &QObjectAdapter::controllerUpdated, this, [this]() {
        this->update();
        emit statusChanged();
        updateScroll();
    });
    connect(objectAdapter.get(), &QObjectAdapter::documentUpdated, this, [this]() {
        guard("Layout", [&] { this->controller->window->layout(); });
        this->update();
        updateScroll();
    });
    connect(objectAdapter.get(), &QObjectAdapter::editorUpdated, this, [this]() {
        this->update();
        emit statusChanged();
        updateModified();
    });
    emit statusChanged();
    updateModified();
    updateScroll();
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

QString MainCanvas::filePath() const
{
    return path;
}

void MainCanvas::setFilePath(const QString &filePath)
{
    if (path == filePath) {
        return;
    }
    path = filePath;
    // On macOS, the title bar shows the icon of the file.
    if (window()) {
        window()->setFilePath(path);
    }
    emit filePathChanged();
}

QString MainCanvas::documentName() const
{
    return path.isEmpty() ? tr("Untitled") : QFileInfo(path).fileName();
}

bool MainCanvas::modified() const
{
    return wasModified;
}

void MainCanvas::updateModified()
{
    // QML reads the property before DocumentManager sets the controller.
    bool isModified = controller && controller->editor->isModified();
    if (isModified == wasModified) {
        return;
    }
    wasModified = isModified;
    emit modifiedChanged();
}

qreal MainCanvas::scrollTop() const
{
    return controller ? controller->window->scrollTop() : 0;
}

void MainCanvas::setScrollTop(qreal top)
{
    // The scroll bar gives back the position it was set to, through a division, so a tiny change is no change.
    constexpr qreal Tolerance = 1e-3;
    if (!controller || std::abs(top - scrollTop()) < Tolerance) {
        return;
    }
    controller->window->scrollTo(static_cast<float>(top));
    updateScroll();
}

qreal MainCanvas::contentHeight() const
{
    return controller ? controller->window->contentHeight() : 0;
}

qreal MainCanvas::viewportHeight() const
{
    return controller ? controller->window->viewportHeight() : 0;
}

void MainCanvas::updateScroll()
{
    auto &window = *controller->window;
    if (window.scrollTop() == lastScrollTop && window.contentHeight() == lastContentHeight && window.viewportHeight() == lastViewportHeight) {
        return;
    }
    lastScrollTop = window.scrollTop();
    lastContentHeight = window.contentHeight();
    lastViewportHeight = window.viewportHeight();
    update();
    emit scrollChanged();
}

QString MainCanvas::save()
{
    return saveTo(path);
}

QString MainCanvas::saveAs(const QUrl &url)
{
    return saveTo(url.toLocalFile());
}

QString MainCanvas::saveTo(const QString &filePath)
{
    // Stays when an exception is caught, which guard logs.
    QString error = tr("The document could not be saved.");
    guard("Save", [&] {
        auto saved = controller->save(qtconv::path(filePath));
        if (!saved) {
            error = QString::fromStdString(saved.error());
            return;
        }
        setFilePath(filePath);
        error.clear();
    });
    return error;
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

    guard("Layout", [&] { controller->window->setWindowSize(qtconv::size(newGeometry.size())); });
    update();
    updateScroll();
}

// A trackpad gives the distance in pixels, and a mouse wheel in steps of 15 degrees, each of which scrolls a few lines.
void MainCanvas::wheelEvent(QWheelEvent *event)
{
    constexpr qreal PixelsPerLine = 20;
    auto pixels = event->pixelDelta().y();
    if (event->pixelDelta().isNull()) {
        pixels = event->angleDelta().y() / 120.0 * QGuiApplication::styleHints()->wheelScrollLines() * PixelsPerLine;
    }
    guard("Scroll", [&] { setScrollTop(scrollTop() - pixels / controller->window->pixelPerEM); });
    event->accept();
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
