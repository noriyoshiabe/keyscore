#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <print>

#include "MusicGlyph.h"
#include "ScoreRenderer.h"

int main(int argc, char *argv[])
{
    auto result = MusicGlyph::loadFont("./Bravura.otf");
    if (!result) {
        std::println(stderr, "MusicGlyph::loadFont() failed.: {}", result.error());
        return -1;
    }

    ScoreRenderer::initialize(result.value());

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
