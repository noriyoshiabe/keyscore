#pragma once

#include "QObjectAdapter.h"
#include "core/Controller.h"
#include "core/Event.h"
#include "core/Type.h"

#include <QPainter>
#include <QPointer>
#include <QQuickPaintedItem>

#include <memory>

class MainCanvas : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT 

public:
    explicit MainCanvas(QQuickItem *parent = nullptr);

protected:
    void paint(QPainter *painter) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    std::shared_ptr<Controller> controller;
    QPointer<QObjectAdapter> objectAdapter;

    MouseButtonKind makeMouseButtonKind(QMouseEvent *event);
    Point makePoint(QMouseEvent *event);
};
