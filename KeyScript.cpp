#include "KeyScript.h"

#include "QtConverter.h"
#include "core/Event.h"

#include <QCoreApplication>
#include <QEvent>
#include <QKeyCombination>
#include <QKeyEvent>
#include <QKeySequence>
#include <QList>
#include <QString>
#include <QWindow>

#include <expected>
#include <optional>

namespace {

std::optional<KeyPlace> placeOnUSKeyboard(Qt::Key key)
{
    switch (key) {
    case Qt::Key_A:
        return KeyPlace::A;
    case Qt::Key_W:
        return KeyPlace::W;
    case Qt::Key_S:
        return KeyPlace::S;
    case Qt::Key_E:
        return KeyPlace::E;
    case Qt::Key_D:
        return KeyPlace::D;
    case Qt::Key_F:
        return KeyPlace::F;
    case Qt::Key_T:
        return KeyPlace::T;
    case Qt::Key_G:
        return KeyPlace::G;
    case Qt::Key_Y:
        return KeyPlace::Y;
    case Qt::Key_H:
        return KeyPlace::H;
    case Qt::Key_U:
        return KeyPlace::U;
    case Qt::Key_J:
        return KeyPlace::J;
    case Qt::Key_K:
        return KeyPlace::K;
    case Qt::Key_O:
        return KeyPlace::O;
    case Qt::Key_L:
        return KeyPlace::L;
    case Qt::Key_P:
        return KeyPlace::P;
    case Qt::Key_Semicolon:
        return KeyPlace::Semicolon;
    case Qt::Key_Apostrophe:
        return KeyPlace::Quote;
    default:
        return std::nullopt;
    }
}

QKeyEvent keyEvent(QEvent::Type type, QKeyCombination combination)
{
    auto place = placeOnUSKeyboard(combination.key());
    auto code = place ? qtconv::nativeKeyCode(*place) : qtconv::NoNoteKeyCode;
    return QKeyEvent(type, combination.key(), combination.keyboardModifiers(), code, code, 0);
}

}

namespace keyscript {

std::expected<void, QString> send(QWindow *window, const QString &keys)
{
    QList<QKeyCombination> combinations;
    for (const QString &token : keys.split(' ', Qt::SkipEmptyParts)) {
        QKeySequence sequence(token, QKeySequence::PortableText);
        if (sequence.count() != 1 || sequence[0].key() == Qt::Key_unknown) {
            return std::unexpected(token);
        }
        combinations.append(sequence[0]);
    }

    for (auto combination : combinations) {
        auto press = keyEvent(QEvent::KeyPress, combination);
        QCoreApplication::sendEvent(window, &press);
        auto release = keyEvent(QEvent::KeyRelease, combination);
        QCoreApplication::sendEvent(window, &release);
    }
    return {};
}

}
