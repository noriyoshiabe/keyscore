#include "MainCanvas.h"
#include "Glyph.h"
#include "FontManager.h"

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

    painter->scale(10, -10);

    painter->setPen(QPen(Qt::black, FontManager::instance().engravingDefaults.staffLineThickness));

    painter->drawLine(QPointF(0, -1.0f), QPointF(100, -1.0f));
    painter->drawLine(QPointF(0,  0.0f), QPointF(100,  0.0f));
    painter->drawLine(QPointF(0,  1.0f), QPointF(100,  1.0f));
    painter->drawLine(QPointF(0,  2.0f), QPointF(100,  2.0f));
    painter->drawLine(QPointF(0,  3.0f), QPointF(100,  3.0f));

    renderer.drawGlyph(painter, FontManager::instance().glyphs[GlyphID::gClef]);

    painter->restore();
}
