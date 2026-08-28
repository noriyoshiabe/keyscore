#include "MainCanvas.h"
#include "MusicGlyph.h"

MainCanvas::MainCanvas(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAntialiasing(true); 
}

void MainCanvas::paint(QPainter *painter)
{
    QRectF sceneRect{0.0, 0.0, width(), height()};

    painter->setPen(QPen(Qt::blue, 3));
    painter->setBrush(QBrush(Qt::lightGray));
    painter->drawRect(sceneRect);

    painter->setPen(Qt::black);
    painter->setFont(QFont("Arial", 20, QFont::Bold));
    painter->drawText(sceneRect, Qt::AlignCenter, "Hello World");

    painter->save();
    painter->translate(50.0, 200.0);
    painter->scale(2.5, 2.5);

    renderer.drawGlyph(painter, MusicGlyph::glyphs[U'\uE050']);

    painter->restore();
}
