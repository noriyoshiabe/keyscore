#pragma once

#include <QQuickPaintedItem>
#include <QPainter>
#include <QPointer>

#include "core/Controller.h"
#include "QObjectAdapter.h"

class MainCanvas : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT 

public:
    explicit MainCanvas(QQuickItem *parent = nullptr);

protected:
    void paint(QPainter *painter) override;

private:
    std::shared_ptr<Controller> controller;
    QPointer<QObjectAdapter> objectAdapter;
};
