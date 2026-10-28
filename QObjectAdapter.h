#pragma once

#include "core/Controller.h"
#include "core/Document.h"
#include "core/Editor.h"

#include <QObject>

class QObjectAdapter : public QObject, public Controller::Observer, public Document::Observer, public Editor::Observer {
    Q_OBJECT
public:
    void update(Controller &controller) override
    {
        emit controllerUpdated();
    }

    void update(Document &document, const ChangeSet &changes) override
    {
        emit documentUpdated();
    }

    void update(Editor &editor) override
    {
        emit editorUpdated();
    }

signals:
    void controllerUpdated();
    void documentUpdated();
    void editorUpdated();
};
