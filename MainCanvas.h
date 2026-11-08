#pragma once

#include "QObjectAdapter.h"
#include "core/Controller.h"

#include <QPainter>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QString>

#include <memory>

class MainCanvas : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)

public:
    explicit MainCanvas(QQuickItem *parent = nullptr);

    std::shared_ptr<Controller> controller;
    std::shared_ptr<QObjectAdapter> objectAdapter;

    void connectObjectAdapter();

    QString status() const;

signals:
    void statusChanged();

protected:
    void paint(QPainter *painter) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
};
