#pragma once

#include <QQuickPaintedItem>
#include <QPainter>

class MainCanvas : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT 

public:
    using QQuickPaintedItem::QQuickPaintedItem;
    void drawCore(QPainter *painter, const QRectF &rect);

protected:
    void paint(QPainter *painter) override;
};
