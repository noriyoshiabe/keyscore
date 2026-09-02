#include "MainCanvas.h"

MainCanvas::MainCanvas(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAntialiasing(true); 
}

void MainCanvas::paint(QPainter *painter)
{
    renderer.render(painter);
}
