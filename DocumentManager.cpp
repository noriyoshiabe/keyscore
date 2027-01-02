#include "DocumentManager.h"

#include "MainCanvas.h"
#include "QObjectAdapter.h"
#include "QtConverter.h"
#include "core/Controller.h"
#include "core/Document.h"
#include "core/MusicFont.h"
#include "core/ParseWarning.h"
#include "core/TextFont.h"
#include "core/Util.h"

#include <QCoreApplication>
#include <QEvent>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLocalSocket>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QRect>
#include <QScreen>
#include <QSettings>
#include <QStringList>
#include <QVariant>
#include <QtLogging>
#include <algorithm>
#include <exception>
#include <expected>
#include <format>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

const QString serverName = "KeyscoreDocumentServer";
const QString activateMessage = "ACTIVATE";
const QString geometryKey = "window/geometry";

namespace {

// Moves the window, and makes it smaller if it must, so that it is on a screen.
// The screen that held it may be gone, as when an external display was disconnected.
QRect fitOnScreen(QRect geometry)
{
    auto *screen = QGuiApplication::screenAt(geometry.center());
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    auto available = screen->availableGeometry();
    geometry.setSize(geometry.size().boundedTo(available.size()));
    geometry.moveLeft(std::clamp(geometry.left(), available.left(), available.right() - geometry.width() + 1));
    geometry.moveTop(std::clamp(geometry.top(), available.top(), available.bottom() - geometry.height() + 1));
    return geometry;
}

// The kinds of the warnings, in the order that they first come.
std::vector<ParseWarningKind> kindsOf(const std::vector<ParseWarning> &warnings)
{
    std::vector<ParseWarningKind> kinds;
    for (auto &warning : warnings) {
        if (!std::ranges::contains(kinds, warning.kind)) {
            kinds.push_back(warning.kind);
        }
    }
    return kinds;
}

// A line for each kind of the warnings, in the order that the kinds first come, with how many there are and where the first is.
QStringList summarizeWarnings(const std::vector<ParseWarning> &warnings)
{
    QStringList lines;
    for (auto kind : kindsOf(warnings)) {
        auto count = static_cast<int>(std::ranges::count(warnings, kind, &ParseWarning::kind));
        auto &first = *std::ranges::find(warnings, kind, &ParseWarning::kind);
        auto message = QString::fromStdString(parseWarningMessage(kind));
        auto place = QString::fromStdString(parseWarningPlace(first));
        if (count == 1) {
            lines.append(DocumentManager::tr("%1, in %2.").arg(message, place));
        }
        else {
            lines.append(DocumentManager::tr("%1, in %n places from %2.", "", count).arg(message, place));
        }
    }
    return lines;
}

// A line for each kind of notation that a file skips: how many kinds there are, and where the first warning is.
QString summarizeFile(const QString &fileName, const std::vector<ParseWarning> &warnings)
{
    auto kinds = kindsOf(warnings).size();
    auto place = QString::fromStdString(parseWarningPlace(warnings.front()));
    if (kinds == 1) {
        return DocumentManager::tr("%1: 1 kind of notation, in %2.").arg(fileName, place);
    }
    return DocumentManager::tr("%1: %n kinds of notation, the first in %2.", "", static_cast<int>(kinds)).arg(fileName, place);
}

// A line for each warning, with its place, after `indent`.
QStringList listWarnings(const std::vector<ParseWarning> &warnings, const QString &indent = QString())
{
    QStringList lines;
    for (auto &warning : warnings) {
        lines.append(QStringLiteral("%1%2: %3").arg(indent, QString::fromStdString(parseWarningPlace(warning)), QString::fromStdString(parseWarningMessage(warning.kind))));
    }
    return lines;
}

}

bool DocumentManager::forwardFiles(const QStringList &filePaths)
{
    QLocalSocket socket;
    socket.connectToServer(serverName);

    if (!socket.waitForConnected(500)) {
        return false;
    }

    // The running instance may have another working directory.
    QStringList paths;
    for (const QString &path : filePaths) {
        paths.append(QFileInfo(path).absoluteFilePath());
    }

    if (paths.isEmpty()) {
        paths.append(activateMessage);
    }

    socket.write(paths.join("\n").toUtf8());
    socket.waitForBytesWritten(1000);
    socket.disconnectFromServer();

    return true;
}

DocumentManager::DocumentManager(QQmlEngine *engine, QSettings *settings, QObject *parent)
    : QObject(parent), engine(engine), settings(settings)
{
    Q_ASSERT(engine != nullptr);

    // Resources are copied next to the executable at build time (see cmake/Resources.cmake).
    resourceDir = QCoreApplication::applicationDirPath() + "/resources";

    auto font = MusicFont::load(qtconv::path(resourceDir + "/Bravura.otf"), qtconv::path(resourceDir + "/Bravura.json"));
    if (!font) {
        throw util::runtime_error("MusicFont::load() failed.: {}", font.error());
    }
    this->font = std::make_shared<MusicFont>(std::move(font.value()));

    auto textFont = TextFont::load(qtconv::path(resourceDir + "/Edwin-Roman.otf"));
    if (!textFont) {
        throw util::runtime_error("TextFont::load() failed.: {}", textFont.error());
    }
    this->textFont = std::make_shared<TextFont>(std::move(textFont.value()));

    QCoreApplication::instance()->installEventFilter(this);
}

DocumentManager::~DocumentManager()
{
    server.close();
}

void DocumentManager::listen()
{
    QLocalServer::removeServer(serverName);
    if (!server.listen(serverName)) {
        throw util::runtime_error("QLocalServer::server() failed.: {}", server.errorString().toStdString());
    }
    connect(&server, &QLocalServer::newConnection, this, &DocumentManager::onNewConnection);
}

void DocumentManager::openFiles(const QStringList &filePaths)
{
    QStringList errors;
    std::vector<std::pair<QString, std::vector<ParseWarning>>> warned;
    for (const QString &path : filePaths) {
        auto opened = openFile(path);
        if (!opened) {
            errors.append(opened.error());
        }
        else if (!opened->empty()) {
            warned.emplace_back(QFileInfo(path).fileName(), std::move(*opened));
        }
    }

    // The app does not run without a window, and the errors need one to show in.
    if (documentWindows.empty()) {
        newDocument();
    }

    // One message for all files, since a message for each window would stack them.
    // With more than one file, the summary has a line for each file, and the details list the warnings under the name of their file.
    QStringList summary;
    QStringList details;
    if (warned.size() == 1) {
        summary = summarizeWarnings(warned.front().second);
        details = listWarnings(warned.front().second);
    }
    else {
        for (auto &[fileName, warnings] : warned) {
            summary.append(summarizeFile(fileName, warnings));
            details.append(fileName);
            details.append(listWarnings(warnings, QStringLiteral("    ")));
        }
    }
    QString text;
    if (!errors.isEmpty() && !warned.empty()) {
        text = tr("Some files could not be opened, and some notation was skipped.");
    }
    else if (!errors.isEmpty()) {
        text = errors.size() == 1 ? tr("The file could not be opened.") : tr("Some files could not be opened.");
    }
    else if (!warned.empty()) {
        text = warned.size() == 1 ? tr("Some notation in %1 was skipped.").arg(warned.front().first) : tr("Some notation was skipped in %n files.", "", static_cast<int>(warned.size()));
    }
    else {
        return;
    }
    showMessage(documentWindows.back(), text, (errors + summary).join("\n"), details.join("\n"));
}

void DocumentManager::showMessage(QQuickWindow *window, const QString &text, const QString &informativeText, const QString &detailedText)
{
    QMetaObject::invokeMethod(window, "showMessage", QVariant(text), QVariant(informativeText), QVariant(detailedText));
}

void DocumentManager::setLogsMessages(bool logs)
{
    logsMessages = logs;
}

void DocumentManager::newDocument()
{
    createWindow(Document::newDocument(), QString());
}

QString DocumentManager::open(const QUrl &url, QQuickWindow *from)
{
    auto filePath = url.toLocalFile();
    if (auto *window = findWindow(filePath)) {
        activateWindow(window);
        return {};
    }

    auto document = load(filePath);
    if (!document) {
        return document.error();
    }

    // An untitled window with no changes is often the one that opened with the app.
    auto *fromCanvas = from ? from->findChild<MainCanvas *>("mainCanvas") : nullptr;
    bool replaces = fromCanvas && fromCanvas->filePath().isEmpty() && !fromCanvas->modified();

    auto *window = createWindow(std::move(document->document), filePath, replaces ? std::optional(from->geometry()) : std::nullopt);
    if (replaces) {
        from->close();
    }
    if (!document->warnings.empty()) {
        auto text = tr("Some notation in %1 was skipped.").arg(QFileInfo(filePath).fileName());
        showMessage(window, text, summarizeWarnings(document->warnings).join("\n"), listWarnings(document->warnings).join("\n"));
    }
    return {};
}

void DocumentManager::cancelQuit()
{
    quitting = false;
}

bool DocumentManager::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::Quit) {
        quitting = true;
    }
    return QObject::eventFilter(watched, event);
}

const std::vector<QPointer<QQuickWindow>> &DocumentManager::windows() const
{
    return documentWindows;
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
        openFiles(filePaths);
    }
}

std::expected<ParsedDocument, QString> DocumentManager::load(const QString &filePath)
{
    // A file that fails to open must not close the windows that are open. See docs/decisions/0003-error-handling.md.
    try {
        auto document = Document::fromFile(qtconv::path(filePath));
        if (!document) {
            qCritical("Cannot open %s: %s", qUtf8Printable(filePath), document.error().c_str());
            return std::unexpected(QString::fromStdString(document.error()));
        }
        return std::move(document.value());
    }
    catch (const std::exception &e) {
        qCritical("Cannot open %s: %s", qUtf8Printable(filePath), e.what());
        return std::unexpected(QString::fromUtf8(e.what()));
    }
}

std::expected<std::vector<ParseWarning>, QString> DocumentManager::openFile(const QString &filePath)
{
    if (auto *window = findWindow(filePath)) {
        activateWindow(window);
        return {};
    }

    auto document = load(filePath);
    if (!document) {
        return std::unexpected(document.error());
    }
    createWindow(std::move(document->document), filePath);
    return std::move(document->warnings);
}

// Paths are compared with links and relative parts resolved, so that one file never opens in two windows.
QQuickWindow *DocumentManager::findWindow(const QString &filePath)
{
    auto canonicalPath = QFileInfo(filePath).canonicalFilePath();
    if (canonicalPath.isEmpty()) {
        return nullptr;
    }

    for (auto &window : documentWindows) {
        auto *canvas = window ? window->findChild<MainCanvas *>("mainCanvas") : nullptr;
        if (canvas && !canvas->filePath().isEmpty() && QFileInfo(canvas->filePath()).canonicalFilePath() == canonicalPath) {
            return window;
        }
    }
    return nullptr;
}

QQuickWindow *DocumentManager::createWindow(Document document, const QString &filePath, std::optional<QRect> geometry)
{
    QQmlComponent component(engine, QUrl(QStringLiteral("qrc:/qt/qml/Application/DocumentWindow.qml")));
    if (component.isError()) {
        throw util::runtime_error("QML Error.: {}", component.errorString().toStdString());
    }

    auto *window = qobject_cast<QQuickWindow *>(component.createWithInitialProperties({{"documentManager", QVariant::fromValue(this)}, {"logsMessages", logsMessages}}));
    if (!window) {
        throw util::runtime_error("qobject_cast<QQuickWindow *> failed.");
    }

    auto *mainCanvas = window->findChild<MainCanvas *>("mainCanvas");
    if (!mainCanvas) {
        throw util::runtime_error("mainCanvas not found in QQuickWindow.");
    }

    if (!geometry) {
        geometry = placementOfNewWindow();
    }
    if (geometry) {
        window->setGeometry(*geometry);
    }

    auto controller = Controller::create(std::make_shared<Document>(std::move(document)), font, textFont);
    controller->window->setWindowSize(qtconv::size(window->size()));
    controller->window->layout();

    mainCanvas->controller = controller;
    mainCanvas->objectAdapter = std::make_shared<QObjectAdapter>();
    mainCanvas->connectController();
    mainCanvas->setFilePath(filePath.isEmpty() ? QString() : QFileInfo(filePath).absoluteFilePath());

    // DocumentWindow.qml can refuse a close to ask about the changes, so the window goes when it is hidden.
    // A quit closes the windows in turn, and stops at the first that refuses to ask about its changes.
    // When that window closes after the answer, the quit goes on to the next.
    connect(window, &QWindow::visibleChanged, window, [this, window](bool visible) {
        if (visible) {
            return;
        }
        window->deleteLater();
        if (quitting && window->property("closeConfirmed").toBool()) {
            QCoreApplication::postEvent(QCoreApplication::instance(), new QEvent(QEvent::Quit));
        }
    });
    connect(window, &QObject::destroyed, this, [this]() {
        std::erase_if(documentWindows, [](const QPointer<QQuickWindow> &w) { return w.isNull(); });
    });
    documentWindows.push_back(window);

    window->show();

    if (settings) {
        for (auto signal : {&QWindow::xChanged, &QWindow::yChanged, &QWindow::widthChanged, &QWindow::heightChanged}) {
            connect(window, signal, this, [this, window]() { rememberPlacement(window); });
        }
    }
    return window;
}

std::optional<QRect> DocumentManager::placementOfNewWindow() const
{
    // About the height of a title bar, as macOS moves the windows it cascades.
    constexpr int CascadeOffset = 22;

    if (!documentWindows.empty()) {
        return fitOnScreen(documentWindows.back()->geometry().translated(CascadeOffset, CascadeOffset));
    }
    if (settings) {
        auto saved = settings->value(geometryKey).toRect();
        if (saved.isValid()) {
            return fitOnScreen(saved);
        }
    }
    return std::nullopt;
}

void DocumentManager::rememberPlacement(QQuickWindow *window)
{
    // A maximized or full screen window would open as large next time, but not in that state.
    if (window->windowStates() & (Qt::WindowMaximized | Qt::WindowFullScreen | Qt::WindowMinimized)) {
        return;
    }
    settings->setValue(geometryKey, window->geometry());
}

void DocumentManager::activateWindow(QQuickWindow *window)
{
    window->show();
    window->raise();
    window->requestActivate();
}

void DocumentManager::activateWindows()
{
    for (auto &window : documentWindows) {
        activateWindow(window);
    }
}
