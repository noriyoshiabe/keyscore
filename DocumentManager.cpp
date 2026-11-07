#include "DocumentManager.h"

#include "MainCanvas.h"
#include "QObjectAdapter.h"
#include "QtConverter.h"
#include "core/Controller.h"
#include "core/Document.h"
#include "core/MusicFont.h"
#include "core/Util.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QLocalSocket>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QtLogging>
#include <exception>
#include <format>
#include <memory>
#include <utility>

const QString serverName = "KeyscoreDocumentServer";
const QString activateMessage = "ACTIVATE";

bool DocumentManager::forwardArguments(const QStringList &arguments)
{
    QLocalSocket socket;
    socket.connectToServer(serverName);

    if (!socket.waitForConnected(500)) {
        return false;
    }

    QStringList paths = arguments;
    if (!paths.isEmpty()) {
        paths.removeFirst();
    }

    if (paths.isEmpty()) {
        paths.append(activateMessage);
    }

    socket.write(paths.join("\n").toUtf8());
    socket.waitForBytesWritten(1000);
    socket.disconnectFromServer();

    return true;
}

DocumentManager::DocumentManager(QQmlEngine *engine, QObject *parent)
    : QObject(parent), engine(engine)
{
    Q_ASSERT(engine != nullptr);
}

DocumentManager::~DocumentManager()
{
    server.close();
}

void DocumentManager::initialize(const QStringList &arguments)
{
    // Resources are copied next to the executable at build time (see cmake/Resources.cmake).
    resourceDir = QCoreApplication::applicationDirPath() + "/resources";

    auto font = MusicFont::load((resourceDir + "/Bravura.otf").toStdString(), (resourceDir + "/Bravura.json").toStdString());
    if (!font) {
        throw util::runtime_error("MusicFont::load() failed.: {}", font.error());
    }
    this->font = std::make_shared<MusicFont>(std::move(font.value()));

    QLocalServer::removeServer(serverName);
    if (!server.listen(serverName)) {
        throw util::runtime_error("QLocalServer::server() failed.: {}", server.errorString().toStdString());
    }
    connect(&server, &QLocalServer::newConnection, this, &DocumentManager::onNewConnection);

    // With no file that opens, an empty document opens, so the app does not run without a window.
    bool opened = false;
    for (const QString &path : arguments.sliced(1)) {
        opened = openNewWindow(path) || opened;
    }
    if (!opened) {
        openNewWindow(Document::newDocument());
    }
}

void DocumentManager::onNewConnection()
{
    QLocalSocket *clientSocket = server.nextPendingConnection();
    if (!clientSocket) {
        return;
    }

    connect(clientSocket, &QLocalSocket::readyRead, this, &DocumentManager::onReadyRead);
    connect(clientSocket, &QLocalSocket::disconnected, clientSocket, &QLocalSocket::deleteLater);
}

void DocumentManager::onReadyRead()
{
    auto *clientSocket = qobject_cast<QLocalSocket *>(sender());
    if (!clientSocket) {
        return;
    }

    QByteArray data = clientSocket->readAll();
    QStringList filePaths = QString::fromUtf8(data).split("\n", Qt::SkipEmptyParts);

    if (filePaths.isEmpty() || filePaths.first() == activateMessage) {
        activateWindows();
    }
    else {
        for (const QString &path : filePaths) {
            openNewWindow(path);
        }
    }
}

bool DocumentManager::openNewWindow(const QString &filePath)
{
    // A file that fails to open must not close the windows that are open. See docs/decisions/0003-error-handling.md.
    try {
        auto document = Document::fromFile(filePath.toStdString(), (resourceDir + "/mnx-schema.json").toStdString());
        if (!document) {
            qCritical("Cannot open %s: %s", qUtf8Printable(filePath), document.error().c_str());
            return false;
        }
        openNewWindow(std::move(document.value()));
        return true;
    }
    catch (const std::exception &e) {
        qCritical("Cannot open %s: %s", qUtf8Printable(filePath), e.what());
        return false;
    }
}

void DocumentManager::openNewWindow(Document document)
{
    QQmlComponent component(engine, QUrl(QStringLiteral("qrc:/qt/qml/Application/DocumentWindow.qml")));
    if (component.isError()) {
        throw util::runtime_error("QML Error.: {}", component.errorString().toStdString());
    }

    auto *window = qobject_cast<QQuickWindow *>(component.create());
    if (!window) {
        throw util::runtime_error("qobject_cast<QQuickWindow *> failed.");
    }

    auto *mainCanvas = window->findChild<MainCanvas *>("mainCanvas");
    if (!mainCanvas) {
        throw util::runtime_error("mainCanvas not found in QQuickWindow.");
    }

    auto controller = Controller::create(std::make_shared<Document>(std::move(document)), font);
    controller->window->setWindowSize(qtconv::size(window->size()));
    controller->window->layout();

    mainCanvas->controller = controller;
    mainCanvas->objectAdapter = std::make_shared<QObjectAdapter>();
    mainCanvas->connectObjectAdapter();

    connect(window, &QQuickWindow::closing, window, &QObject::deleteLater);
    connect(window, &QObject::destroyed, this, [this]() {
        std::erase_if(windows, [](const QPointer<QQuickWindow> &w) { return w.isNull(); });
    });
    windows.push_back(window);

    window->show();
}

void DocumentManager::activateWindows()
{
    for (auto &window : windows) {
        window->show();
        window->raise();
        window->requestActivate();
    }
}
