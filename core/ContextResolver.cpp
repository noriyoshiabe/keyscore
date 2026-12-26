#include "ContextResolver.h"

#include "Document.h"
#include "Type.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>

namespace {

template <typename T>
std::shared_ptr<T> lastAtOrBefore(const std::map<Fraction, std::shared_ptr<T>> &changes, Fraction time)
{
    auto it = changes.upper_bound(time);
    return it == changes.begin() ? nullptr : std::prev(it)->second;
}

int stepIndex(NoteStep step)
{
    static constexpr NoteStep StepOrder[] = {NoteStep::C, NoteStep::D, NoteStep::E, NoteStep::F, NoteStep::G, NoteStep::A, NoteStep::B};
    return std::ranges::find(StepOrder, step) - std::ranges::begin(StepOrder);
}

// The number of diatonic steps from C0, ignoring alter. Staff positions differ by the same amount.
int diatonic(NoteStep step, int octave)
{
    return octave * 7 + stepIndex(step);
}

// The pitch on the line that a clef sign marks: G4 for G, F3 for F and C4 for C.
// A percussion clef stands on the middle line, and the staff reads as with a G clef, so its line is B4.
int diatonicOfClef(ClefSign sign)
{
    switch (sign) {
    case ClefSign::G:
        return diatonic(NoteStep::G, 4);
    case ClefSign::P:
        return diatonic(NoteStep::B, 4);
    case ClefSign::F:
        return diatonic(NoteStep::F, 3);
    case ClefSign::C:
        return diatonic(NoteStep::C, 4);
    }
    throw std::logic_error("Unknown ClefSign");
}

}

ContextResolver::ContextResolver(const Document &document)
    : document(document)
{
}

ClefEvent ContextResolver::clefAt(const Staff &staff, Fraction time) const
{
    if (auto clefEvent = lastAtOrBefore(staff.clefEvents, time)) {
        return *clefEvent;
    }
    return {.time = time, .sign = ClefSign::G, .staffPosition = -2};
}

KeySignature ContextResolver::keySignatureAt(Fraction time) const
{
    if (auto keySignature = lastAtOrBefore(document.keySignatures, time)) {
        return *keySignature;
    }
    return {.time = time, .fifths = 0};
}

int ContextResolver::fifthsAt(Fraction time) const
{
    return keySignatureAt(time).fifths;
}

int ContextResolver::fifthsBefore(Fraction time) const
{
    auto it = document.keySignatures.lower_bound(time);
    return it == document.keySignatures.begin() ? 0 : std::prev(it)->second->fifths;
}

std::shared_ptr<const TimeSignature> ContextResolver::timeSignatureAt(Fraction time) const
{
    return lastAtOrBefore(document.timeTable.timeSignatures, time);
}

int ContextResolver::alterAt(const Staff &staff, Fraction time, NoteStep step, int octave) const
{
    // An accidental holds for notes of the same step and octave on the same staff until the barline.
    // Ties across the barline are not handled yet.
    auto measureStart = document.timeTable.timeForMeasure(document.timeTable.measureForTime(time));

    std::optional<Fraction> lastTime;
    int alter = 0;
    for (auto &voice : staff.voices) {
        auto begin = voice->events.lower_bound(measureStart);
        auto end = voice->events.lower_bound(time);
        for (auto it = begin; it != end; ++it) {
            if (!it->second->is<NoteEvent>()) {
                continue;
            }
            for (auto &note : it->second->as<NoteEvent>().notes) {
                if (note->pitch.step == step && note->pitch.octave == octave && (!lastTime || *lastTime <= it->first)) {
                    lastTime = it->first;
                    alter = note->pitch.alter;
                }
            }
        }
    }
    if (lastTime) {
        return alter;
    }
    return keyAlterAt(time, step);
}

int ContextResolver::keyAlterAt(Fraction time, NoteStep step) const
{
    // Sharps are added in the order F C G D A E B, and flats in the reverse order.
    // So the key with `fifths` sharps raises the first `fifths` steps of that order.
    static constexpr NoteStep SharpOrder[] = {NoteStep::F, NoteStep::C, NoteStep::G, NoteStep::D, NoteStep::A, NoteStep::E, NoteStep::B};
    auto fifths = fifthsAt(time);
    auto index = std::ranges::find(SharpOrder, step) - std::ranges::begin(SharpOrder);
    if (0 < fifths && index < fifths) {
        return 1;
    }
    if (fifths < 0 && 7 - index <= -fifths) {
        return -1;
    }
    return 0;
}

int ContextResolver::staffPosition(const Staff &staff, Fraction time, const Pitch &pitch) const
{
    auto clef = clefAt(staff, time);
    return clef.staffPosition + diatonic(pitch.step, pitch.octave) - diatonicOfClef(clef.sign);
}
