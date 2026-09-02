#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <print>

#include "Document.h"
#include "FontManager.h"

int main(int argc, char *argv[])
{
    auto result = FontManager::instance().load("./Bravura.otf", "./Bravura.json");
    if (!result) {
        std::println(stderr, "FontManager::instance().load() failed.: {}", result.error());
        return -1;
    }

    auto documentResult = Document::load("./HelloWorld.mnx");
    if (!documentResult) {
        std::println(stderr, "Document::load() failed.: {}", documentResult.error());
        return -1;
    }
    std::println(stderr, "{}", documentResult.value().dump());

    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    const QUrl url(QStringLiteral("qrc:/qt/qml/Application/main.qml"));
    
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated, &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);
    
    engine.load(url);
    return app.exec();
}
