#pragma once

#include "QObjectAdapter.h"
#include "core/Action.h"
#include "core/Controller.h"
#include "core/Responder.h"

#include <QPainter>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QString>
#include <QUrl>

#include <functional>
#include <memory>

class MainCanvas;

// The end of the responder chain of the core.
// It turns the actions that need the app, such as saving, into signals of the canvas for DocumentWindow.qml.
class CanvasResponder : public Responder {
public:
    explicit CanvasResponder(MainCanvas *canvas)
        : canvas(canvas) {}

    std::function<void(Responder &, const Action &)> respondsTo(const Action &action) override;

private:
    QPointer<MainCanvas> canvas;
};

class MainCanvas : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    // The local path of the file, or empty for a document that was never saved.
    Q_PROPERTY(QString filePath READ filePath NOTIFY filePathChanged)
    Q_PROPERTY(QString documentName READ documentName NOTIFY filePathChanged)
    Q_PROPERTY(bool modified READ modified NOTIFY modifiedChanged)
    // In staff spaces, as Window keeps them.
    Q_PROPERTY(qreal scrollTop READ scrollTop WRITE setScrollTop NOTIFY scrollChanged)
    Q_PROPERTY(qreal contentHeight READ contentHeight NOTIFY scrollChanged)
    Q_PROPERTY(qreal viewportHeight READ viewportHeight NOTIFY scrollChanged)

public:
    explicit MainCanvas(QQuickItem *parent = nullptr);

    std::shared_ptr<Controller> controller;
    std::shared_ptr<QObjectAdapter> objectAdapter;

    void connectController();

    QString status() const;
    QString filePath() const;
    void setFilePath(const QString &filePath);
    QString documentName() const;
    bool modified() const;
    qreal scrollTop() const;
    void setScrollTop(qreal top);
    qreal contentHeight() const;
    qreal viewportHeight() const;

    // Both return the reason when the file cannot be written, or an empty string.
    // `save` writes to the file of the document, so it needs one.
    Q_INVOKABLE QString save();
    Q_INVOKABLE QString saveAs(const QUrl &url);

signals:
    void statusChanged();
    void filePathChanged();
    void modifiedChanged();
    void scrollChanged();

    void newDocumentRequested();
    void openRequested();
    void saveRequested();
    void saveAsRequested();
    void closeRequested();

protected:
    void paint(QPainter *painter) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    std::shared_ptr<CanvasResponder> responder;
    QString path;
    bool wasModified = false;
    float lastScrollTop = 0;
    float lastContentHeight = 0;
    float lastViewportHeight = 0;

    void updateModified();
    // Tells QML when the layout, a resize or the core has moved the scroll.
    void updateScroll();
    QString saveTo(const QString &filePath);
};
