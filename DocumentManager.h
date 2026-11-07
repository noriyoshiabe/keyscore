#pragma once

#include "core/Document.h"
#include "core/MusicFont.h"

#include <QLocalServer>
#include <QObject>
#include <QQuickWindow>
#include <QString>
#include <QStringList>
#include <memory>
#include <vector>

class QQmlEngine;

class DocumentManager : public QObject {
    Q_OBJECT
public:
    static bool forwardArguments(const QStringList &arguments);

    explicit DocumentManager(QQmlEngine *engine, QObject *parent = nullptr);
    ~DocumentManager();

    void initialize(const QStringList &arguments);

private slots:
    void onNewConnection();
    void onReadyRead();

private:
    QQmlEngine *engine;
    QLocalServer server;

    std::vector<QPointer<QQuickWindow>> windows;
    std::shared_ptr<const MusicFont> font;
    QString resourceDir;

    // Logs the error and returns false when the file does not open.
    bool openNewWindow(const QString &filePath);
    void openNewWindow(Document document);
    void activateWindows();
};
