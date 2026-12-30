#pragma once

#include <QString>
#include <QWindow>

#include <expected>

namespace keyscript {

// Sends the keys, separated by spaces, to the window, each as a press and a release.
// A key is written as QKeySequence writes it, such as "A", "8", "Enter", "Space" or "Ctrl+S".
// A letter, `;` or `'` is the key at its place on a US keyboard, so it types a note as that key does on every keyboard.
// Keys held together, as in a chord, cannot be written.
// Returns the first key that cannot be read, and sends none of them then.
std::expected<void, QString> send(QWindow *window, const QString &keys);

}
