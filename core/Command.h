#pragma once

#include "Cursor.h"
#include "Document.h"
#include "Type.h"

#include <memory>
#include <string>
#include <unordered_set>

class Editor;

class Command {
public:
    virtual ~Command() = default;

    virtual void execute(Editor &editor) = 0;
    virtual void undo(Editor &editor) {}
    virtual void redo(Editor &editor) { execute(editor); }

    virtual std::string description() = 0;
};

class NoteCommand : public Command {
public:
    NoteCommand(Editor &editor, NoteStep step);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() override;

private:
    std::shared_ptr<Voice> voice;
    std::shared_ptr<NoteEvent> noteEvent;
    std::unordered_set<ID> selectedIDs;
    Cursor cursor;
};
