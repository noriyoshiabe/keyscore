#pragma once

#include "Document.h"
#include "Type.h"

#include <functional>
#include <memory>
#include <optional>
#include <vector>

// Where `string` of `tuning` plays `pitch`, or none when the fret would be outside 0 to MaxFret.
std::optional<TabPosition> tabPositionOn(const std::vector<Pitch> &tuning, int string, const Pitch &pitch);

// A note of a chord to put on a string.
struct StringNote {
    Pitch pitch;
    // A note that keeps `tab`, which may be none, instead of getting a string.
    bool keeps = false;
    std::optional<TabPosition> tab;
};

// The cheapest way to put the notes of a chord on different strings of `tuning`, by the cost of docs/decisions/0051-string-assignment.md.
// The notes that keep their places take their strings first.
// As many of the others as can get a string get one, and the rest get none.
// `handPosition` is the fret where the hand is.
std::vector<std::optional<TabPosition>> assignStrings(const std::vector<Pitch> &tuning, const std::vector<StringNote> &notes, float handPosition);

// The middle of the fretted notes of the last note event before `time` in `voice` that has any, or fret 0 when there is none.
float handPositionBefore(const Voice &voice, Fraction time);

// Where `note` is played after its pitch changed: on its string if that string plays the new pitch, or else on a string chosen again, away from the other notes of its chord.
// None when the part has no tuning.
std::optional<TabPosition> tabAfterPitchChange(const Note &note);

// The tab positions of `notes`, a chord at `time` in `voice`, where the notes for which `keeps` is true stay where they are.
// Empty when the part has no tuning.
std::vector<std::optional<TabPosition>> chooseStrings(const Voice &voice, Fraction time, const std::vector<std::shared_ptr<Note>> &notes, const std::function<bool(const Note &)> &keeps);
