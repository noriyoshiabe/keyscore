#include "Beaming.h"

#include "Document.h"
#include "LayoutPlan.h"
#include "Type.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace {

const Fraction Half(1, 2);
const Fraction Quarter(1, 4);
const Fraction Eighth(1, 8);

struct Span {
    Fraction begin;
    Fraction end;

    Fraction length() const { return end - begin; }
};

// The start of the `size` long part that `time` is in, when the parts are counted from zero.
Fraction floorTo(Fraction time, Fraction size)
{
    return time - time % size;
}

// The beat that `offset` from the start of a measure is in, as beams show it.
// - A quarter, in a meter of quarters or longer units.
// - Three units in 6/8, 9/8 and 12/8.
// - Otherwise the units of a meter such as 4/8 go in twos, and the last three of an odd count together, so 7/8 is 2 + 2 + 3.
//   5/8 is 3 + 2.
Span beatAt(const TimeSignature &timeSignature, Fraction offset)
{
    auto count = timeSignature.count;
    if (timeSignature.unit < 8) {
        auto begin = floorTo(offset, Quarter);
        return {begin, begin + Quarter};
    }

    auto units = [&](int number) { return Fraction(number, timeSignature.unit); };
    if (count % 3 == 0) {
        auto begin = floorTo(offset, units(3));
        return {begin, begin + units(3)};
    }
    if (count == 5) {
        return offset < units(3) ? Span{units(0), units(3)} : Span{units(3), units(5)};
    }
    auto begin = floorTo(offset, units(2));
    if (count % 2 == 1 && 3 < count) {
        begin = std::min(begin, units(count - 3));
        if (begin == units(count - 3)) {
            return {begin, units(count)};
        }
    }
    return {begin, begin + units(2)};
}

bool isPlainEighth(const NotePlan &note, const Voice &voice)
{
    return note.duration.base == NoteValueBase::eighth && note.duration.dots == 0 && !voice.tupletAt(note.time);
}

// Where eighths are joined over the beats around `offset`, or none:
// two quarters from the start or the middle of a measure such as 4/4 and 2/2, and a measure of 3/4 that is all eighths.
// Notes with other beams in the same place are joined by the beat, so that the beats can be seen.
std::optional<Span> eighthsAround(const std::vector<NotePlan> &notes, const Voice &voice, const TimeSignature &timeSignature, Fraction measureStart, Fraction offset)
{
    auto inHalves = timeSignature.unit < 4 || (timeSignature.unit == 4 && (timeSignature.count == 2 || timeSignature.count == 4));
    auto inThree = timeSignature.unit == 4 && timeSignature.count == 3;
    if (!inHalves && !inThree) {
        return std::nullopt;
    }

    auto begin = inThree ? Fraction::zero() : floorTo(offset, Half);
    auto span = Span{begin, begin + (inThree ? Quarter * Fraction(3, 1) : Half)};
    int eighths = 0;
    for (auto &note : notes) {
        auto noteOffset = note.time - measureStart;
        if (beamCount(note.duration.base) == 0 || noteOffset < span.begin || span.end <= noteOffset) {
            continue;
        }
        if (!isPlainEighth(note, voice)) {
            return std::nullopt;
        }
        ++eighths;
    }
    if (inThree && eighths < 6) {
        return std::nullopt;
    }
    return span;
}

// Where a note stands for its beams.
struct Place {
    // The start of the notes that one beam can join.
    Fraction group;
    // The start of the part of the group that the beams after the first stay in, when they are broken: an eighth, or a tuplet shorter than a beat.
    Fraction part;
    // The tuplet shorter than a beat that the note is in, or nullptr.
    std::shared_ptr<const TupletGroup> tuplet;
    // The time from the start of the group, or of that tuplet, as it is written.
    Fraction written;
};

Place placeOf(const NotePlan &note, const std::vector<NotePlan> &notes, const Voice &voice, const TimeSignature &timeSignature, Fraction measureStart)
{
    auto offset = note.time - measureStart;
    auto beat = beatAt(timeSignature, offset);

    if (auto tuplet = voice.tupletAt(note.time)) {
        auto writtenPerReal = Fraction(tuplet->actual, tuplet->normal);
        auto written = (note.time - tuplet->time) * writtenPerReal;
        auto partInTuplet = [&](Fraction size) { return tuplet->time + floorTo(written, size) / writtenPerReal; };

        // A tuplet longer than a beat is joined by the quarters written in it.
        if (beat.length() < tuplet->duration) {
            return {partInTuplet(Quarter), partInTuplet(Eighth), nullptr, written % Quarter};
        }
        // A tuplet of a beat, or over two beats, stands alone.
        auto start = tuplet->time - measureStart;
        if (beat.length() == tuplet->duration || start < beat.begin || beat.end < start + tuplet->duration) {
            return {tuplet->time, partInTuplet(Eighth), nullptr, written};
        }
        return {measureStart + beat.begin, tuplet->time, tuplet, written};
    }

    auto span = isPlainEighth(note, voice) ? eighthsAround(notes, voice, timeSignature, measureStart, offset).value_or(beat) : beat;
    auto written = offset - span.begin;
    return {measureStart + span.begin, measureStart + span.begin + floorTo(written, Eighth), nullptr, written};
}

}

int beamCount(NoteValueBase base)
{
    return std::max(0, static_cast<int>(NoteValueBase::quarter) - static_cast<int>(base));
}

void joinWithBeams(std::vector<NotePlan> &notes, const Voice &voice, const TimeSignature &timeSignature, Fraction measureStart)
{
    constexpr int BeamsOf32nd = 3;

    std::vector<Place> places;
    for (auto &note : notes) {
        places.push_back(placeOf(note, notes, voice, timeSignature, measureStart));
    }

    auto has32nds = [&](Fraction group) {
        for (std::size_t i = 0; i < notes.size(); ++i) {
            if (places[i].group == group && BeamsOf32nd <= beamCount(notes[i].duration.base)) {
                return true;
            }
        }
        return false;
    };

    for (std::size_t i = 0; i < notes.size(); ++i) {
        auto &note = notes[i];
        auto &place = places[i];

        // A hook points to the notes that fill the next longer value together with its note.
        // So the 16th after a dotted eighth points back, and one before it forward.
        auto writtenValue = Fraction(1, 4 << beamCount(note.duration.base));
        note.hookForward = place.written % (writtenValue * Fraction(2, 1)) == Fraction::zero();

        note.beamsToNext = 0;
        if (i + 1 == notes.size()) {
            continue;
        }
        // Notes with a rest between them are not joined.
        auto &next = notes[i + 1];
        auto &nextPlace = places[i + 1];
        if (place.group != nextPlace.group || note.time + note.duration.time != next.time) {
            continue;
        }
        note.beamsToNext = std::min(beamCount(note.duration.base), beamCount(next.duration.base));
        if (place.part != nextPlace.part && (place.tuplet != nextPlace.tuplet || has32nds(place.group))) {
            note.beamsToNext = std::min(note.beamsToNext, 1);
        }
    }
}
