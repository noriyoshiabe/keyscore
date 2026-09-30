#pragma once

#include "core/Event.h"
#include "core/Type.h"

#include <QtEvents>

namespace qtconv {
    Key key(int key);
    KeyModifier modifier(Qt::KeyboardModifiers qModifiers);

    MouseButton mouseButton(QMouseEvent *qEvent);
    Point point(QPointF point);

    MouseEvent mouseEvent(QMouseEvent *qEvent, MouseEventType type);
    KeyEvent keyEvent(QKeyEvent *qEvent);

    Size size(QSize size);
}
