#pragma once

#include <QLocalServer>
#include <QObject>
#include <QQuickWindow>
#include <QStringList>
#include <vector>

class QQmlEngine;

class DocumentManager : public QObject {
    Q_OBJECT
public:
    explicit DocumentManager(QQmlEngine *engine, QObject *parent = nullptr);
    ~DocumentManager();

    bool forwardArguments(const QStringList &arguments);

private slots:
    void onNewConnection();
    void onReadyRead();

private:
    QQmlEngine *engine;
    QLocalServer server;
    std::vector<QPointer<QQuickWindow>> windows;

    void openNewWindow(const QString &filePath);
    void activateWindows();
};
