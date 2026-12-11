#include "QtConverter.h"

#include "core/Event.h"
#include "core/Type.h"

#include <QString>

#include <filesystem>

namespace qtconv {

Key key(int key)
{
#define CASE(qt, core) case qt: return core
    switch (key) {
        CASE(Qt::Key_0, Key::Num0);
        CASE(Qt::Key_1, Key::Num1);
        CASE(Qt::Key_2, Key::Num2);
        CASE(Qt::Key_3, Key::Num3);
        CASE(Qt::Key_4, Key::Num4);
        CASE(Qt::Key_5, Key::Num5);
        CASE(Qt::Key_6, Key::Num6);
        CASE(Qt::Key_7, Key::Num7);
        CASE(Qt::Key_8, Key::Num8);
        CASE(Qt::Key_9, Key::Num9);
        CASE(Qt::Key_A, Key::A);
        CASE(Qt::Key_B, Key::B);
        CASE(Qt::Key_C, Key::C);
        CASE(Qt::Key_D, Key::D);
        CASE(Qt::Key_E, Key::E);
        CASE(Qt::Key_F, Key::F);
        CASE(Qt::Key_G, Key::G);
        CASE(Qt::Key_H, Key::H);
        CASE(Qt::Key_K, Key::K);
        CASE(Qt::Key_M, Key::M);
        CASE(Qt::Key_N, Key::N);
        CASE(Qt::Key_O, Key::O);
        CASE(Qt::Key_P, Key::P);
        CASE(Qt::Key_Q, Key::Q);
        CASE(Qt::Key_R, Key::R);
        CASE(Qt::Key_S, Key::S);
        CASE(Qt::Key_T, Key::T);
        CASE(Qt::Key_V, Key::V);
        CASE(Qt::Key_W, Key::W);
        CASE(Qt::Key_Z, Key::Z);
        CASE(Qt::Key_Period, Key::Period);
        CASE(Qt::Key_Slash, Key::Slash);
        CASE(Qt::Key_Minus, Key::Minus);
        CASE(Qt::Key_Equal, Key::Equal);
        CASE(Qt::Key_AsciiCircum, Key::AsciiCircum);
        CASE(Qt::Key_Space, Key::Space);
        CASE(Qt::Key_Tab, Key::Tab);
        CASE(Qt::Key_Return, Key::Enter);
        CASE(Qt::Key_Enter, Key::Enter);
        CASE(Qt::Key_Escape, Key::Escape);
        CASE(Qt::Key_Backspace, Key::Backspace);
        CASE(Qt::Key_Delete, Key::Delete);
        CASE(Qt::Key_Left, Key::Left);
        CASE(Qt::Key_Right, Key::Right);
        CASE(Qt::Key_Up, Key::Up);
        CASE(Qt::Key_Down, Key::Down);
        CASE(Qt::Key_Home, Key::Home);
        CASE(Qt::Key_End, Key::End);
        CASE(Qt::Key_PageUp, Key::PageUp);
        CASE(Qt::Key_PageDown, Key::PageDown);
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

KeyEvent keyEvent(QKeyEvent *qEvent, KeyEventType type)
{
    return KeyEvent(type, key(qEvent->key()), modifier(qEvent->modifiers()), qEvent->isAutoRepeat());
}

Size size(QSize size)
{
    return {static_cast<float>(size.width()), static_cast<float>(size.height())};
}

Size size(QSizeF size)
{
    return {static_cast<float>(size.width()), static_cast<float>(size.height())};
}

std::filesystem::path path(const QString &path)
{
    return std::filesystem::path(path.toStdU16String());
}
}
