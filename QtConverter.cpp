#include "QtConverter.h"

#include "core/Event.h"
#include "core/Type.h"

namespace qtconv {

Key key(int key)
{
#define CASE(qt, core) case qt: return core
    switch (key) {
        CASE(Qt::Key_1, Key::Num1);
        CASE(Qt::Key_2, Key::Num2);
        CASE(Qt::Key_4, Key::Num4);
        CASE(Qt::Key_8, Key::Num8);
        CASE(Qt::Key_A, Key::A);
        CASE(Qt::Key_B, Key::B);
        CASE(Qt::Key_C, Key::C);
        CASE(Qt::Key_D, Key::D);
        CASE(Qt::Key_E, Key::E);
        CASE(Qt::Key_F, Key::F);
        CASE(Qt::Key_G, Key::G);
        CASE(Qt::Key_Z, Key::Z);
    default: return Key::Unknown;
    }
#undef CASE
}

KeyModifier modifier(Qt::KeyboardModifiers qModifiers)
{
    auto modifier = KeyModifier::None;

    if (qModifiers & Qt::ShiftModifier) {
        modifier |= KeyModifier::Shift;
    }

    // Qt reports the Command key on macOS as ControlModifier, and the Control key as MetaModifier.
    // So Control in the core means Command on macOS. See docs/decisions/0012-key-matching.md.
    if (qModifiers & Qt::ControlModifier) {
        modifier |= KeyModifier::Control;
    }

    if (qModifiers & Qt::AltModifier) {
        modifier |= KeyModifier::Alt;
    }

    if (qModifiers & Qt::MetaModifier) {
        modifier |= KeyModifier::Super;
    }

    return modifier;
}

MouseButton mouseButton(QMouseEvent *qEvent)
{
    auto button = qEvent->button();

    if (button != Qt::NoButton) {
#define CASE(qt, core) case qt: return core
        switch (button) {
            CASE(Qt::LeftButton, MouseButton::Left);
            CASE(Qt::MiddleButton, MouseButton::Middle);
            CASE(Qt::RightButton, MouseButton::Right);
        default: return MouseButton::None;
        }
#undef CASE
    }

    auto buttons = qEvent->buttons();

#define CASE(qt, core) if (buttons & qt) return core
    CASE(Qt::LeftButton, MouseButton::Left);
    CASE(Qt::MiddleButton, MouseButton::Middle);
    CASE(Qt::RightButton, MouseButton::Right);
#undef CASE

    return MouseButton::None;
}

Point point(QPointF point)
{
    return {static_cast<float>(point.x()), static_cast<float>(point.y())};
}

MouseEvent mouseEvent(QMouseEvent *qEvent, MouseEventType type)
{
    return MouseEvent(type, mouseButton(qEvent), point(qEvent->position()));
}

KeyEvent keyEvent(QKeyEvent *qEvent)
{
    return KeyEvent(key(qEvent->key()), modifier(qEvent->modifiers()), qEvent->isAutoRepeat());
}

Size size(QSize size)
{
    return {static_cast<float>(size.width()), static_cast<float>(size.height())};
}

Size size(QSizeF size)
{
    return {static_cast<float>(size.width()), static_cast<float>(size.height())};
}

}
