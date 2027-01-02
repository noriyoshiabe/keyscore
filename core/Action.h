#pragma once

#include "Responder.h"
#include "Util.h"

#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>

class Responder;

class Action {
public:
    constexpr Action(const char *name)
        : name(name), hash(util::fnv1a(name)) {}

    constexpr const char *c_str() const { return name; }
    constexpr operator uint32_t() const { return hash; }
    // The name is left out, because equal string literals can have different addresses in different translation units.
    constexpr bool operator==(const Action &other) const { return hash == other.hash; }

    static bool send(Responder &from, const Action &action);

    template <typename T>
    static std::function<void(Responder &, const Action &)> respondWith(T *receiver, void (T::*fn)(Responder &, const Action &))
    {
        return [receiver, fn](Responder &from, const Action &action) {
            (receiver->*fn)(from, action);
        };
    }

private:
    const char *name;
    uint32_t hash;
};

constexpr Action operator""_Action(const char *name, size_t)
{
    return Action(name);
}

template <>
struct std::formatter<Action> : util::plain_formatter {
    auto format(const Action &action, std::format_context &ctx) const
    {
        return std::format_to(ctx.out(), "{}", action.c_str());
    }
};

constexpr Action ActionClick = "Click"_Action;

// The place of the key of the event gives the pitch.
constexpr Action ActionNote = "Note"_Action;

// Change the spelling of entered notes. The key of the usual one is `0`, which is a fret on a tab row.
constexpr Action ActionLetterAbove = "LetterAbove"_Action;
constexpr Action ActionLetterBelow = "LetterBelow"_Action;
constexpr Action ActionUsualSpelling = "UsualSpelling"_Action;

// Starts a note value on every row, where the digits alone type frets on a tab row.
constexpr Action ActionStartNoteValue = "StartNoteValue"_Action;
// The key of the event gives the typed character.
constexpr Action ActionTypeNoteValue = "TypeNoteValue"_Action;
constexpr Action ActionConfirm = "Confirm"_Action;
constexpr Action ActionCancel = "Cancel"_Action;
constexpr Action ActionBackspace = "Backspace"_Action;
constexpr Action ActionDelete = "Delete"_Action;

constexpr Action ActionRest = "Rest"_Action;
constexpr Action ActionHold = "Hold"_Action;
constexpr Action ActionTie = "Tie"_Action;
constexpr Action ActionSlur = "Slur"_Action;

// Open a field of the status area. See docs/decisions/0060-fields-for-structure.md.
constexpr Action ActionTimeSignatureField = "TimeSignatureField"_Action;
constexpr Action ActionKeySignatureField = "KeySignatureField"_Action;
constexpr Action ActionClefField = "ClefField"_Action;
constexpr Action ActionBarlineField = "BarlineField"_Action;
constexpr Action ActionPartBelowField = "PartBelowField"_Action;
constexpr Action ActionPartAboveField = "PartAboveField"_Action;
constexpr Action ActionInstrumentField = "InstrumentField"_Action;

constexpr Action ActionMovePartUp = "MovePartUp"_Action;
constexpr Action ActionMovePartDown = "MovePartDown"_Action;

constexpr Action ActionPreviousEvent = "PreviousEvent"_Action;
constexpr Action ActionNextEvent = "NextEvent"_Action;
constexpr Action ActionPreviousMeasure = "PreviousMeasure"_Action;
constexpr Action ActionNextMeasure = "NextMeasure"_Action;
constexpr Action ActionPreviousScreen = "PreviousScreen"_Action;
constexpr Action ActionNextScreen = "NextScreen"_Action;
constexpr Action ActionStartOfPiece = "StartOfPiece"_Action;
constexpr Action ActionEndOfPiece = "EndOfPiece"_Action;

constexpr Action ActionRowAbove = "RowAbove"_Action;
constexpr Action ActionRowBelow = "RowBelow"_Action;
constexpr Action ActionNextVoice = "NextVoice"_Action;

constexpr Action ActionPitchUp = "PitchUp"_Action;
constexpr Action ActionPitchDown = "PitchDown"_Action;
constexpr Action ActionPitchOctaveUp = "PitchOctaveUp"_Action;
constexpr Action ActionPitchOctaveDown = "PitchOctaveDown"_Action;
constexpr Action ActionOctaveUp = "OctaveUp"_Action;
constexpr Action ActionOctaveDown = "OctaveDown"_Action;
constexpr Action ActionNoteToStringAbove = "NoteToStringAbove"_Action;
constexpr Action ActionNoteToStringBelow = "NoteToStringBelow"_Action;

// Only debug builds have a key for it. See Editor::cycleNotation.
constexpr Action ActionCycleNotation = "CycleNotation"_Action;

constexpr Action ActionUndo = "Undo"_Action;
constexpr Action ActionRedo = "Redo"_Action;

// The core passes these to Controller::appResponder, because they need the windows and the file dialogs of the app.
constexpr Action ActionNewDocument = "NewDocument"_Action;
constexpr Action ActionOpen = "Open"_Action;
constexpr Action ActionSave = "Save"_Action;
constexpr Action ActionSaveAs = "SaveAs"_Action;
constexpr Action ActionClose = "Close"_Action;
