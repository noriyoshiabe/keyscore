#include "PitchSpelling.h"

#include "ContextResolver.h"
#include "Document.h"
#include "Type.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>

namespace {

constexpr NoteStep Steps[] = {NoteStep::C, NoteStep::D, NoteStep::E, NoteStep::F, NoteStep::G, NoteStep::A, NoteStep::B};

int stepSemitones(NoteStep step)
{
    switch (step) {
    case NoteStep::C:
        return 0;
    case NoteStep::D:
        return 2;
    case NoteStep::E:
        return 4;
    case NoteStep::F:
        return 5;
    case NoteStep::G:
        return 7;
    case NoteStep::A:
        return 9;
    case NoteStep::B:
        return 11;
    }
    throw std::logic_error("Unknown NoteStep");
}

}

int semitones(const Pitch &pitch)
{
    return pitch.octave * 12 + stepSemitones(pitch.step) + pitch.alter;
}

Pitch spellPitch(int semitones, int direction, const std::function<int(NoteStep, int)> &alterInEffect, const std::function<int(NoteStep)> &keyAlter)
{
    std::optional<Pitch> best;
    auto bestRank = std::numeric_limits<int>::max();

    for (auto step : Steps) {
        for (int alter = -2; alter <= 2; ++alter) {
            // B sharp 3 sounds as C4, so the octave comes from the step and the alter, not from semitones / 12.
            auto rest = semitones - stepSemitones(step) - alter;
            if (rest % 12 != 0) {
                continue;
            }
            auto octave = rest / 12;

            int rank;
            if (alter == alterInEffect(step, octave)) {
                rank = alter == keyAlter(step) ? 1 : 0;
            }
            else if (alter == 0) {
                rank = 2;
            }
            else if (alter == direction) {
                rank = 3;
            }
            else {
                rank = 4 + std::abs(alter);
            }

            if (rank < bestRank) {
                bestRank = rank;
                best = Pitch{.alter = static_cast<int16_t>(alter), .octave = static_cast<int16_t>(octave), .step = step};
            }
        }
    }

    // Every semitone has a spelling with an alter of -1, 0 or 1.
    return *best;
}

namespace {

Pitch spellAt(const Document &document, const Staff &staff, Fraction time, int semitones, int direction)
{
    auto resolver = ContextResolver(document);
    auto alterInEffect = [&](NoteStep step, int octave) { return resolver.alterAt(staff, time, step, octave); };
    auto keyAlter = [&](NoteStep step) { return resolver.keyAlterAt(time, step); };
    return spellPitch(semitones, direction, alterInEffect, keyAlter);
}

struct NotePlace {
    std::shared_ptr<const Staff> staff;
    Fraction time;
};

NotePlace placeOf(const Note &note)
{
    auto noteEvent = note.parent.lock();
    auto voice = noteEvent ? noteEvent->parent.lock() : nullptr;
    auto staff = voice ? voice->parent.lock() : nullptr;
    if (!staff) {
        throw std::logic_error("The note is not in a staff.");
    }
    return {staff, noteEvent->time};
}

}

Pitch usualPitch(const Document &document, const Staff &staff, Fraction time, int semitones)
{
    auto resolver = ContextResolver(document);
    return spellAt(document, staff, time, semitones, resolver.fifthsAt(time) < 0 ? -1 : 1);
}

Pitch fretPitch(const Document &document, const Staff &staff, Fraction time, TabPosition tab)
{
    auto part = staff.parent.lock();
    if (!part || tab.string < 1 || static_cast<int>(part->tuning.size()) < tab.string) {
        throw std::logic_error("The tuning has no such string.");
    }

    return usualPitch(document, staff, time, semitones(part->tuning[tab.string - 1]) + tab.fret);
}

Pitch movedPitch(const Document &document, const Note &note, int delta, PitchStep step)
{
    if (step == PitchStep::Octave) {
        auto pitch = note.pitch;
        pitch.octave = static_cast<int16_t>(std::clamp(pitch.octave + delta, MinOctave, MaxOctave));
        return pitch;
    }

    auto place = placeOf(note);
    return spellAt(document, *place.staff, place.time, semitones(note.pitch) + delta, delta < 0 ? -1 : 1);
}

Pitch respelledPitch(const Document &document, const Note &note, Spelling spelling)
{
    if (spelling == Spelling::Usual) {
        auto place = placeOf(note);
        return usualPitch(document, *place.staff, place.time, semitones(note.pitch));
    }

    constexpr int StepCount = std::size(Steps);
    auto index = static_cast<int>(std::ranges::find(Steps, note.pitch.step) - std::ranges::begin(Steps)) + (spelling == Spelling::LetterAbove ? 1 : -1);
    auto pitch = Pitch{.alter = 0, .octave = note.pitch.octave, .step = Steps[(index + StepCount) % StepCount]};
    if (index < 0) {
        --pitch.octave;
    }
    else if (index == StepCount) {
        ++pitch.octave;
    }

    auto alter = semitones(note.pitch) - semitones(pitch);
    if (2 < std::abs(alter)) {
        return note.pitch;
    }
    pitch.alter = static_cast<int16_t>(alter);
    return pitch;
}
