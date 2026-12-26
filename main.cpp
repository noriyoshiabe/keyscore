#include "DocumentManager.h"
#include "KeyScript.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlFileSelector>
#include <QQuickWindow>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QtLogging>
#include <QtQml/QQmlExtensionPlugin>

#include <cstring>
#include <string_view>

// The QML module is in the static library keyscore-app, which the tests also use.
Q_IMPORT_QML_PLUGIN(ApplicationPlugin)

namespace {

const char *keysName = "keys";
const char *grabName = "grab";

// `--keys` and `--grab` let an agent or a script see what the app shows.
// The platform has to be chosen before QGuiApplication, so the arguments are looked at before the parser.
bool isScripted(int argc, char *argv[])
{
    for (int i = 1; i < argc; ++i) {
        std::string_view argument = argv[i];
        if (argument.starts_with("--keys") || argument.starts_with("--grab")) {
            return true;
        }
    }
    return false;
}

// Types the keys in the last window, saves the window as an image, and returns the exit code.
// It does not touch a running instance, so it can run next to one.
int runScript(DocumentManager &documentManager, const QCommandLineParser &parser)
{
    documentManager.openFiles(parser.positionalArguments());
    auto *window = documentManager.windows().back().data();

    auto deadline = QDeadlineTimer(5000);
    while (!window->isExposed() && !deadline.hasExpired()) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    }
    if (!window->isExposed()) {
        qCritical("The window was not shown.");
        return 1;
    }

    if (parser.isSet(keysName)) {
        if (auto sent = keyscript::send(window, parser.value(keysName)); !sent) {
            qCritical("Cannot read the key: %s", qUtf8Printable(sent.error()));
            return 1;
        }
        QCoreApplication::processEvents();
    }

    if (parser.isSet(grabName)) {
        auto path = parser.value(grabName);
        if (!window->grabWindow().save(path)) {
            qCritical("Cannot save the image: %s", qUtf8Printable(path));
            return 1;
        }
    }
    return 0;
}

}

int main(int argc, char *argv[])
{
    // The window of a script is not shown on the screen, unless QT_QPA_PLATFORM names another platform.
    bool scripted = isScripted(argc, argv);
    if (scripted && qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }

    QGuiApplication app(argc, argv);
    // QSettings stores the settings under these names, in ~/Library/Preferences/com.abechan0212.Keyscore.plist on macOS.
    // See docs/decisions/0047-organization-domain.md.
    // TODO: Take them from CMake cache variables, with these as the defaults.
    QCoreApplication::setOrganizationName("abechan0212");
    QCoreApplication::setOrganizationDomain("abechan0212.com");
    QCoreApplication::setApplicationName("Keyscore");
    QQmlApplicationEngine engine;
    // Picks the files of the current style for the dialogs that Qt draws, such as the message dialogs on Linux.
    // The engine sets one up only when it loads a file itself, and DocumentManager creates the windows with QQmlComponent.
    // Without it, these dialogs take the Basic style, which cuts off long button texts.
    QQmlFileSelector fileSelector(&engine);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addPositionalArgument("files", QCoreApplication::translate("main", "MNX files to open."), "[files...]");
    parser.addOption(QCommandLineOption(keysName, QCoreApplication::translate("main", "Types the keys, separated by spaces, such as \"8 Enter C D E\"."), "keys"));
    parser.addOption(QCommandLineOption(grabName, QCoreApplication::translate("main", "Saves the window as an image, after the keys, and quits."), "image"));
    parser.process(app);

    // A scripted run neither reads nor changes the place of the windows, so that it gives the same image wherever it runs.
    if (scripted) {
        DocumentManager documentManager(&engine);
        documentManager.setLogsMessages(true);
        return runScript(documentManager, parser);
    }

    QSettings settings;
    DocumentManager documentManager(&engine, &settings);

    if (DocumentManager::forwardFiles(parser.positionalArguments())) {
        return 0;
    }

    documentManager.listen();
    documentManager.openFiles(parser.positionalArguments());

    return app.exec();
}
