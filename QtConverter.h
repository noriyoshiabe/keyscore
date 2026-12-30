#pragma once

#include "core/Event.h"
#include "core/Type.h"

#include <QString>
#include <QtEvents>
#include <QtTypes>

#include <filesystem>
#include <optional>

namespace qtconv {
Key key(int key);
// The code that this system gives the key at `place`, as QKeyEvent has it.
quint32 nativeKeyCode(KeyPlace place);
// The code of an event for a key that is not a note key.
// The code 0 of an event made without one is the key `A` on macOS.
constexpr quint32 NoNoteKeyCode = 0xffff;
std::optional<KeyPlace> keyPlace(const QKeyEvent &qEvent);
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
