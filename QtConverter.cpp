#include "QtConverter.h"

#include "core/Event.h"
#include "core/Type.h"

#include <QString>
#include <QtEvents>
#include <QtTypes>

#include <algorithm>
#include <array>
#include <filesystem>
#include <optional>

namespace {

struct NativeKey {
    KeyPlace place;
    quint32 code;
};

#if defined(Q_OS_MACOS)
// The virtual key codes kVK_ANSI_A and so on of Events.h in HIToolbox, which name the places of a US keyboard on every layout.
constexpr auto NativeKeys = std::to_array<NativeKey>({
    {KeyPlace::A, 0x00},
    {KeyPlace::W, 0x0d},
    {KeyPlace::S, 0x01},
    {KeyPlace::E, 0x0e},
    {KeyPlace::D, 0x02},
    {KeyPlace::F, 0x03},
    {KeyPlace::T, 0x11},
    {KeyPlace::G, 0x05},
    {KeyPlace::Y, 0x10},
    {KeyPlace::H, 0x04},
    {KeyPlace::U, 0x20},
    {KeyPlace::J, 0x26},
    {KeyPlace::K, 0x28},
    {KeyPlace::O, 0x1f},
    {KeyPlace::L, 0x25},
    {KeyPlace::P, 0x23},
    {KeyPlace::Semicolon, 0x29},
    {KeyPlace::Quote, 0x27},
});
#elif defined(Q_OS_LINUX)
// The X key codes, which are those of linux/input-event-codes.h plus 8. Qt gives the same ones on Wayland.
constexpr auto NativeKeys = std::to_array<NativeKey>({
    {KeyPlace::A, 38},
    {KeyPlace::W, 25},
    {KeyPlace::S, 39},
    {KeyPlace::E, 26},
    {KeyPlace::D, 40},
    {KeyPlace::F, 41},
    {KeyPlace::T, 28},
    {KeyPlace::G, 42},
    {KeyPlace::Y, 29},
    {KeyPlace::H, 43},
    {KeyPlace::U, 30},
    {KeyPlace::J, 44},
    {KeyPlace::K, 45},
    {KeyPlace::O, 32},
    {KeyPlace::L, 46},
    {KeyPlace::P, 33},
    {KeyPlace::Semicolon, 47},
    {KeyPlace::Quote, 48},
});
#else
// TODO: The scan codes of Windows. Until then the note keys do nothing there.
constexpr std::array<NativeKey, 0> NativeKeys;
#endif

quint32 nativeKeyCode(const QKeyEvent &qEvent)
{
#if defined(Q_OS_MACOS)
    return qEvent.nativeVirtualKey();
#else
    return qEvent.nativeScanCode();
#endif
}

}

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
        CASE(Qt::Key_I, Key::I);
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
        CASE(Qt::Key_Less, Key::Less);
        CASE(Qt::Key_Greater, Key::Greater);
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

quint32 nativeKeyCode(KeyPlace place)
{
    auto it = std::ranges::find(NativeKeys, place, &NativeKey::place);
    return it == NativeKeys.end() ? NoNoteKeyCode : it->code;
}

std::optional<KeyPlace> keyPlace(const QKeyEvent &qEvent)
{
    auto it = std::ranges::find(NativeKeys, ::nativeKeyCode(qEvent), &NativeKey::code);
    return it == NativeKeys.end() ? std::nullopt : std::optional(it->place);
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
    return KeyEvent(type, key(qEvent->key()), modifier(qEvent->modifiers()), qEvent->isAutoRepeat(), keyPlace(*qEvent));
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
