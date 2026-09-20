#pragma once

#include "QObjectAdapter.h"
#include "core/Controller.h"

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

private:
    std::shared_ptr<Controller> controller;
    QPointer<QObjectAdapter> objectAdapter;
};
