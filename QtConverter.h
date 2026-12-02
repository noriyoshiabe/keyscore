#pragma once

#include "core/Event.h"
#include "core/Type.h"

#include <QString>
#include <QtEvents>

#include <filesystem>

namespace qtconv {
Key key(int key);
KeyModifier modifier(Qt::KeyboardModifiers qModifiers);

MouseButton mouseButton(QMouseEvent *qEvent);
Point point(QPointF point);

MouseEvent mouseEvent(QMouseEvent *qEvent, MouseEventType type);
KeyEvent keyEvent(QKeyEvent *qEvent, KeyEventType type);

Size size(QSize size);
Size size(QSizeF size);

// Through UTF-16, so the path has every character on Windows too, where a narrow string takes the code page of the system.
std::filesystem::path path(const QString &path);
}
