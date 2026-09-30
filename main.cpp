#include "DocumentManager.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    auto arguments = QCoreApplication::arguments();

    if (DocumentManager::forwardArguments(arguments)) {
        return 0; 
    }

    DocumentManager documentManager(&engine);
    documentManager.initialize(arguments);

    return app.exec();
}
