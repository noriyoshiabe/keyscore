#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <print>

#include "FontManager.h"
#include "MNX.h"
#include "DocumentReader.h"

int main(int argc, char *argv[])
{
    auto result = FontManager::instance().load("./Bravura.otf", "./Bravura.json");
    if (!result) {
        std::println(stderr, "FontManager::instance().load() failed.: {}", result.error());
        return -1;
    }

    auto mnxResult = MNX::load("./HelloWorld.mnx");
    if (!mnxResult) {
        std::println(stderr, "MNX::load() failed.: {}", mnxResult.error());
        return -1;
    }
    std::println(stderr, "{}", mnxResult.value().dump());

    auto [document, errors] = DocumentReader::read(mnxResult.value());
    std::println(stderr, "{}", document);
    std::println(stderr, "{}", errors);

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
