#pragma once

#include "Cursor.h"
#include "Document.h"
#include "Type.h"

#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

class Editor;

class Command {
public:
    virtual ~Command() = default;

    virtual void execute(Editor &editor) = 0;
    virtual void undo(Editor &editor) {}
    virtual void redo(Editor &editor) { execute(editor); }

    virtual std::string description() = 0;
};

// Changes the pitches of notes, keeping the cursor and the selection.
class PitchCommand : public Command {
public:
    PitchCommand(std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() override;

private:
    std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches;
    std::vector<std::pair<std::shared_ptr<Note>, Pitch>> oldPitches;
};

class NoteCommand : public Command {
public:
    NoteCommand(Editor &editor, NoteStep step, std::optional<int> alter);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() override;

private:
    std::shared_ptr<Voice> voice;
    std::shared_ptr<NoteEvent> noteEvent;
    std::unordered_set<ID> selectedIDs;
    Cursor cursor;
};
