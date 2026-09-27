#include "Command.h"

#include "Document.h"
#include "Editor.h"
#include "Type.h"

#include <algorithm>
#include <format>
#include <memory>
#include <string>

SelectCommand::SelectCommand(ID targetID) : targetID(targetID)
{
}

void SelectCommand::execute(Editor &editor)
{
    if (editor.selectedIDs.contains(targetID)) {
        return;
    }

    editor.selectedIDs.clear();
    editor.selectedIDs.insert(targetID);
}

std::string SelectCommand::description()
{
    return std::format("SelectCommand(targetID={})", targetID);
}

void DeselectCommand::execute(Editor &editor)
{
    editor.selectedIDs.clear();
}

std::string DeselectCommand::description()
{
    return std::format("DeselectCommand()");
}

NoteCommand::NoteCommand(Editor &editor, NoteStep step)
{
    // XXX for now

    noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = Fraction(1, 1);
    noteEvent->duration.time = Fraction(1, 1);
    noteEvent->duration.base = NoteValueBase::whole;
    noteEvent->duration.dots = 0;
    noteEvent->parent = editor.document->parts[0]->voices[0];

    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch.alter = 0;
    note->pitch.octave = 4;
    note->pitch.step = step;
    note->parent = noteEvent;

    noteEvent->notes.push_back(note);
}

void NoteCommand::execute(Editor &editor)
{
    // XXX for now

    auto voice = noteEvent->parent.lock();
    if (!voice) {
        return;
    }

    voice->events.insert({noteEvent->time, noteEvent});

    editor.document->notify();
}

void NoteCommand::undo(Editor &editor)
{
    // XXX for now

    auto voice = noteEvent->parent.lock();
    if (!voice) {
        return;
    }

    auto [low, high] = voice->events.equal_range(noteEvent->time);
    auto it = std::find_if(low, high, [&](const auto &pair) {
        return pair.second->id == noteEvent->id;
    });

    if (it != high) {
        voice->events.erase(it);
        editor.document->notify();
    }
}

std::string NoteCommand::description()
{
    // XXX for now
    return std::format("NoteCommand(noteEvent.id={})", noteEvent->id);
}
