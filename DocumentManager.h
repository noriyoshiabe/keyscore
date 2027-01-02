#pragma once

#include "core/Document.h"
#include "core/MusicFont.h"
#include "core/ParseWarning.h"
#include "core/TextFont.h"

#include <QLocalServer>
#include <QObject>
#include <QPointer>
#include <QQuickWindow>
#include <QRect>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QtQmlIntegration>
#include <expected>
#include <memory>
#include <optional>
#include <vector>

class MainCanvas;
class QEvent;
class QQmlEngine;
class QSettings;

// Opens the windows of the app, one for each document.
class DocumentManager : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("DocumentManager is created by main.cpp.")
public:
    // Sends the files to the instance that is already running, which opens them.
    // Returns false when no instance is running.
    static bool forwardFiles(const QStringList &filePaths);

    // Throws when a font in the resources does not load.
    // With `settings`, a window opens where the last window was, as large as it was.
    // Without them, as in the tests and scripted runs, the windows open at the size of DocumentWindow.qml.
    explicit DocumentManager(QQmlEngine *engine, QSettings *settings = nullptr, QObject *parent = nullptr);
    ~DocumentManager();

    // Receives the files that the next instances of the app forward.
    void listen();
    // Opens each file in its own window, and shows in one message the reasons of the files that do not open and the warnings of those that do.
    // With no window open after them, an empty document opens.
    void openFiles(const QStringList &filePaths);

    // Writes the messages of the windows opened after this to the log, instead of showing them.
    // A message takes the keys from the score, which a scripted run types.
    void setLogsMessages(bool logs);

    Q_INVOKABLE void newDocument();
    // Opens the file in a new window, or brings forward the window that already has it.
    // When `from` is untitled and has no changes, the new window takes its place.
    // The new window shows the warnings of the file.
    // Returns the reason when the file does not open, or an empty string.
    Q_INVOKABLE QString open(const QUrl &url, QQuickWindow *from);

    // A window that asked about its changes stays open, so the quit that closed it stops.
    Q_INVOKABLE void cancelQuit();

    const std::vector<QPointer<QQuickWindow>> &windows() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onNewConnection();
    void onReadyRead();

private:
    QQmlEngine *engine;
    QSettings *settings;
    QLocalServer server;

    std::vector<QPointer<QQuickWindow>> documentWindows;
    std::shared_ptr<const MusicFont> font;
    std::shared_ptr<const TextFont> textFont;
    QString resourceDir;
    // Set from a quit until a window cancels it.
    bool quitting = false;
    bool logsMessages = false;

    std::expected<ParsedDocument, QString> load(const QString &filePath);
    // Opens the file, or brings forward the window that already has it.
    // Returns the warnings of the file, none when its window was open, or the reason when the file does not open.
    std::expected<std::vector<ParseWarning>, QString> openFile(const QString &filePath);
    // Shows a message in `window`. `detailedText` is shown on request, and can be long.
    void showMessage(QQuickWindow *window, const QString &text, const QString &informativeText, const QString &detailedText = QString());
    QQuickWindow *findWindow(const QString &filePath);
    QQuickWindow *createWindow(Document document, const QString &filePath, std::optional<QRect> geometry = std::nullopt);
    // Where a new window goes: a little below and right of the last window, or where the last window was before the app quit.
    std::optional<QRect> placementOfNewWindow() const;
    void rememberPlacement(QQuickWindow *window);
    void activateWindow(QQuickWindow *window);
    void activateWindows();
};
