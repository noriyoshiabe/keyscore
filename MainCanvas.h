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

    // Both return the reason when the file cannot be written, or an empty string.
    // `save` writes to the file of the document, so it needs one.
    Q_INVOKABLE QString save();
    Q_INVOKABLE QString saveAs(const QUrl &url);

signals:
    void statusChanged();
    void filePathChanged();
    void modifiedChanged();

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
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    std::shared_ptr<CanvasResponder> responder;
    QString path;
    bool wasModified = false;

    void updateModified();
    QString saveTo(const QString &filePath);
};
