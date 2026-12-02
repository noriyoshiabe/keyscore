#include "KeyScript.h"

#include <QCoreApplication>
#include <QKeyCombination>
#include <QKeyEvent>
#include <QKeySequence>
#include <QList>
#include <QString>
#include <QWindow>

#include <expected>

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
        QKeyEvent press(QEvent::KeyPress, combination.key(), combination.keyboardModifiers());
        QCoreApplication::sendEvent(window, &press);
        QKeyEvent release(QEvent::KeyRelease, combination.key(), combination.keyboardModifiers());
        QCoreApplication::sendEvent(window, &release);
    }
    return {};
}

}
