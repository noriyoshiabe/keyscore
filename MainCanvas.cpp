#include "MainCanvas.h"

void MainCanvas::drawCore(QPainter *painter, const QRectF &rect)
{
    painter->setRenderHint(QPainter::Antialiasing);

    painter->setPen(QPen(Qt::blue, 3));
    painter->setBrush(QBrush(Qt::lightGray));
    painter->drawRect(rect);

    painter->setPen(Qt::black);
    painter->setFont(QFont("Arial", 20, QFont::Bold));
    painter->drawText(rect, Qt::AlignCenter, "Hello World");
}

void MainCanvas::paint(QPainter *painter)
{
    QRectF sceneRect{0.0, 0.0, width(), height()};
    drawCore(painter, sceneRect);
}
