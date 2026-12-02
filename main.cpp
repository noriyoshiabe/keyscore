#include "DocumentManager.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QtQml/QQmlExtensionPlugin>

// The QML module is in the static library keyscore-app, which the tests also use.
Q_IMPORT_QML_PLUGIN(ApplicationPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    auto arguments = QCoreApplication::arguments();

    if (DocumentManager::forwardArguments(arguments)) {
        return 0;
    }

    DocumentManager documentManager(&engine);
    documentManager.listen();
    documentManager.openFiles(arguments.sliced(1));

    return app.exec();
}
