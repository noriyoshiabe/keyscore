#pragma once

#include <QQuickPaintedItem>
#include <QPainter>
#include <QPointer>

#include "ModelRepresentation.h"

class MainCanvas : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT 

public:
    explicit MainCanvas(QQuickItem *parent = nullptr);

protected:
    void paint(QPainter *painter) override;

private:
    QPointer<ModelRepresentation> modelR;
};
