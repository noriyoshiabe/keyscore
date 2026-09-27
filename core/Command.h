#pragma once

#include "Document.h"
#include "Type.h"

#include <memory>
#include <string>

class Editor;

class Command {
public:
    virtual ~Command() = default;

    virtual void execute(Editor &editor) = 0;
    virtual void undo(Editor &editor) {}
    virtual void redo(Editor &editor) { execute(editor); }

    virtual std::string description() = 0;
};

class SelectCommand : public Command {
public:
    SelectCommand(ID targetID);

    void execute(Editor &editor) override;
    std::string description() override;

private:
    ID targetID;
};

class DeselectCommand : public Command {
public:
    void execute(Editor &editor) override;
    std::string description() override;
};

class NoteCommand : public Command {
public:
    NoteCommand(Editor &editor, NoteStep step);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() override;

private:
    std::shared_ptr<NoteEvent> noteEvent;
};
