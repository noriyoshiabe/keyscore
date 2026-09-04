#include "MainCanvas.h"
#include "Document.h"
#include "MusicFont.h"
#include "Editor.h"
#include "RootGeometry.h"
#include "ScoreGeometry.h"
#include "ScreenRenderer.h"

#include <format>
#include <print>

// For now
static auto __modelR = std::make_shared<ModelRepresentation>();

MainCanvas::MainCanvas(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    auto document = Document::load("./HelloWorld.mnx");
    if (!document) {
        throw std::format("Document::load() failed.: {}", document.error());
    }

    auto font = MusicFont::load("./Bravura.otf", "./Bravura.json");
    if (!font) {
        throw std::format("MusicFont::load() failed.: {}", font.error());
    }

    std::println(stderr, "{}", document.value().dump());

    RootGeometry root;
    ScoreGeometry score;
    root.scores.push_back(std::make_unique<ScoreGeometry>(std::move(score)));

    auto model = std::make_shared<Model>();
    model->document = std::make_shared<Document>(std::move(document.value()));
    model->font = std::make_shared<MusicFont>(std::move(font.value()));
    model->editor = std::make_unique<Editor>();
    model->editor->document = model->document;
    model->geometry = std::make_unique<RootGeometry>(std::move(root));

    __modelR->model = model;
    model->addObserver(__modelR);

    modelR = __modelR.get();

    setAntialiasing(true); 
}

void MainCanvas::paint(QPainter *painter)
{
    ScreenRenderer renderer(*painter, *modelR->model->font);
    modelR->model->geometry->accept(renderer);
}
