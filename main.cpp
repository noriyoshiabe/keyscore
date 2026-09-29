#include "DocumentManager.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    DocumentManager documentManager(&engine);
    if (documentManager.forwardArguments(QCoreApplication::arguments())) {
        return 0; 
    }

    return app.exec();
}
