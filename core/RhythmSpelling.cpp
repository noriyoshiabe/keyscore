#include "RhythmSpelling.h"

#include "Document.h"
#include "Type.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

// From the longest to the shortest, each half of the one before.
const std::pair<Fraction, NoteValueBase> NoteValueBases[] = {
    {Fraction(16, 1), NoteValueBase::duplexMaxima},
    {Fraction(8, 1), NoteValueBase::maxima},
    {Fraction(4, 1), NoteValueBase::longa},
    {Fraction(2, 1), NoteValueBase::breve},
    {Fraction(1, 1), NoteValueBase::whole},
    {Fraction(1, 2), NoteValueBase::half},
    {Fraction(1, 4), NoteValueBase::quarter},
    {Fraction(1, 8), NoteValueBase::eighth},
    {Fraction(1, 16), NoteValueBase::_16th},
    {Fraction(1, 32), NoteValueBase::_32nd},
    {Fraction(1, 64), NoteValueBase::_64th},
    {Fraction(1, 128), NoteValueBase::_128th},
};

using Pieces = std::map<int, std::vector<SpelledPiece>>;

// The beats of a measure, which the notes and rests are written to show.
// The rules follow common practice, as in Elaine Gould, Behind Bars.
// See docs/decisions/0035-rhythm-spelling-rules.md.
struct Meter {
    Fraction beat;
    // A beat of three, as the dotted quarter of 6/8.
    bool compound;
    // The middle of a measure of four beats, as beat 3 of 4/4, which is shown like a barline.
    std::optional<Fraction> middle;

    bool isOnBeat(Fraction offset) const { return offset % beat == Fraction::zero(); }
};

// 6/8, 9/8 and 12/8 have beats of three units. Other meters, such as 5/8, have a beat of one unit for now.
Meter meterOf(const TimeSignature &timeSignature)
{
    auto compound = 3 < timeSignature.count && timeSignature.count % 3 == 0 && 8 <= timeSignature.unit;
    auto beat = Fraction(compound ? 3 : 1, timeSignature.unit);
    auto beats = compound ? timeSignature.count / 3 : timeSignature.count;
    return {beat, compound, beats == 4 ? std::optional(beat * Fraction(2, 1)) : std::nullopt};
}

// The meter of the measure that starts at `measureStart`, or none without time signatures.
std::optional<Meter> meterAt(const TimeTable &timeTable, Fraction measureStart)
{
    auto it = timeTable.timeSignatures.upper_bound(measureStart);
    if (it == timeTable.timeSignatures.begin()) {
        return std::nullopt;
    }
    return meterOf(*std::prev(it)->second);
}

// Where a note from `begin` to `end` in a measure has to be split to show the beats, or none.
// The times are from the start of the measure.
// - A note from a beat to a beat can cross any beat, as a half note from beat 2 of 4/4.
// - A note from a beat to the middle of a beat does not cross the middle of the measure, as a dotted quarter from beat 2 of 4/4.
// - A note from the middle of a beat is split at the next beat, as a quarter from the second eighth of beat 2 of 4/4.
//   Only a note of one beat from the middle of a beat to the middle of the next, as the quarter of eighth, quarter, eighth,
//   keeps across the beat in a simple meter, as long as it does not cross the middle of the measure.
std::optional<Fraction> beatSplit(const Meter &meter, Fraction begin, Fraction end)
{
    auto crossesMiddle = meter.middle && begin < *meter.middle && *meter.middle < end;
    if (meter.isOnBeat(begin)) {
        if (meter.isOnBeat(end) || !crossesMiddle) {
            return std::nullopt;
        }
        return meter.middle;
    }

    auto nextBeat = begin - begin % meter.beat + meter.beat;
    if (end <= nextBeat) {
        return std::nullopt;
    }
    auto halfBeat = meter.beat / Fraction(2, 1);
    if (!meter.compound && begin % meter.beat == halfBeat && end - begin == meter.beat && !crossesMiddle) {
        return std::nullopt;
    }
    return nextBeat;
}

// Adds the pieces of a note from `begin` to `end` in a measure, split to show the beats, then into note values.
// The times are from the start of the measure.
void spellNote(std::vector<std::pair<Fraction, NoteValue>> &pieces, const Meter &meter, Fraction begin, Fraction end)
{
    if (auto split = beatSplit(meter, begin, end)) {
        spellNote(pieces, meter, begin, *split);
        spellNote(pieces, meter, *split, end);
        return;
    }
    auto values = noteValuesFor(end - begin);
    if (values.empty()) {
        return;
    }
    if (values.size() == 1) {
        pieces.emplace_back(begin, values[0]);
        return;
    }
    // Longer than one note value, the longest first.
    spellNote(pieces, meter, begin, begin + values[0].time);
    spellNote(pieces, meter, begin + values[0].time, end);
}

// The rest at `offset` from the start of a measure, with `room` before the next note, or none.
// Rests show the beats more strictly than notes:
// - A rest longer than a beat is only half of a measure of four beats, from its start or its middle, in a simple meter.
//   So 3/4 has no half rests, and a compound meter has a dotted rest for each beat.
// - A rest from a beat is one beat, as a quarter rest in 4/4 or a dotted quarter rest in 6/8.
// - Inside a beat, a rest is the longest that fits and starts at a multiple of its own length from the start of the beat.
//   From the start of a beat of a simple meter it can be dotted, as a dotted eighth rest in 2/4.
std::optional<NoteValue> restAt(const Meter &meter, Fraction offset, Fraction room)
{
    if (meter.middle && !meter.compound && (offset == Fraction::zero() || offset == *meter.middle) && *meter.middle <= room) {
        return singleNoteValue(*meter.middle);
    }
    if (meter.isOnBeat(offset) && meter.beat <= room) {
        return singleNoteValue(meter.beat);
    }

    auto inBeat = offset % meter.beat;
    room = std::min(room, meter.beat - inBeat);
    for (auto &[time, base] : NoteValueBases) {
        auto dotted = time * Fraction(3, 2);
        if (!meter.compound && inBeat == Fraction::zero() && dotted < meter.beat && dotted <= room) {
            return NoteValue{dotted, base, 1};
        }
        if (time <= room && inBeat % time == Fraction::zero()) {
            return NoteValue{time, base, 0};
        }
    }
    return std::nullopt;
}

// Adds the rests for the gap [begin, end) of a measure.
// A gap that is not a sum of note values stays partly empty.
void addRests(std::vector<SpelledPiece> &pieces, const std::optional<Meter> &meter, Fraction begin, Fraction end, Fraction measureStart, Fraction measureEnd)
{
    // A whole rest stands for an empty measure, whatever the time signature.
    if (begin == measureStart && end == measureEnd) {
        pieces.push_back({begin, NoteValue{end - begin, NoteValueBase::whole, 0}, nullptr});
        return;
    }
    // Without a time signature, there is no measure to fill.
    if (!meter) {
        return;
    }

    auto time = begin;
    while (time < end) {
        auto rest = restAt(*meter, time - measureStart, end - time);
        if (!rest) {
            return;
        }
        pieces.push_back({time, *rest, nullptr});
        time += rest->time;
    }
}

// Adds the rests for the gap [begin, end) inside a tuplet, in the note values written in the tuplet.
// They are found as by addRests, in written time from the start of the tuplet, and then scaled to real time.
void addTupletRests(std::vector<SpelledPiece> &pieces, const TupletGroup &tuplet, Fraction begin, Fraction end)
{
    auto writtenPerReal = Fraction(tuplet.actual, tuplet.normal);
    auto time = begin;
    while (time < end) {
        auto offset = (time - tuplet.time) * writtenPerReal;
        auto remaining = (end - time) * writtenPerReal;
        auto base = std::ranges::find_if(NoteValueBases, [&](auto &value) {
            return value.first <= Fraction(1, 1) && value.first <= remaining && (offset % value.first) == Fraction::zero();
        });
        if (base == std::ranges::end(NoteValueBases)) {
            return;
        }
        auto duration = base->first / writtenPerReal;
        pieces.push_back({time, NoteValue{duration, base->second, 0}, nullptr});
        time += duration;
    }
}

// Adds the rests for the gap [begin, end) of a measure, in the values of the tuplets of the voice where the gap is inside one.
void addGapRests(std::vector<SpelledPiece> &pieces, const Voice &voice, const std::optional<Meter> &meter, Fraction begin, Fraction end, Fraction measureStart, Fraction measureEnd)
{
    auto time = begin;
    while (time < end) {
        if (auto tuplet = voice.tupletAt(time)) {
            auto until = std::min(end, tuplet->end());
            addTupletRests(pieces, *tuplet, time, until);
            time = until;
            continue;
        }
        auto next = voice.tuplets.upper_bound(time);
        auto until = next == voice.tuplets.end() ? end : std::min(end, next->first);
        addRests(pieces, meter, time, until, measureStart, measureEnd);
        time = until;
    }
}

void addNoteEvent(Pieces &pieces, const TimeTable &timeTable, const Voice &voice, std::shared_ptr<const NoteEvent> noteEvent)
{
    SpelledPiece *previous = nullptr;
    auto addPiece = [&](Fraction time, const NoteValue &duration) {
        auto &measurePieces = pieces[timeTable.measureForTime(time)];
        if (previous && !noteEvent->notes.empty()) {
            previous->tiedToNext = true;
        }
        previous = &measurePieces.emplace_back(time, duration, noteEvent);
    };

    auto measureEnd = [&](Fraction time) {
        return timeTable.timeForMeasure(timeTable.measureForTime(time) + 1);
    };

    auto time = noteEvent->time;
    auto end = time + noteEvent->duration;

    // The pieces of a note in a tuplet take the note values written in the tuplet, scaled to real time.
    auto writtenPerReal = Fraction(1, 1);
    if (auto tuplet = voice.tupletAt(noteEvent->time)) {
        writtenPerReal = Fraction(tuplet->actual, tuplet->normal);
    }

    while (time < end) {
        // A TimeTable without time signatures has no barlines.
        auto pieceEnd = timeTable.timeSignatures.empty() ? end : std::min(end, measureEnd(time));
        auto measureStart = timeTable.timeForMeasure(timeTable.measureForTime(time));
        auto meter = meterAt(timeTable, measureStart);

        // TODO: Show the beats of a tuplet too. Its notes are only split into the note values written in it.
        if (writtenPerReal == Fraction(1, 1) && meter) {
            std::vector<std::pair<Fraction, NoteValue>> spelled;
            spellNote(spelled, *meter, time - measureStart, pieceEnd - measureStart);
            for (auto &[offset, value] : spelled) {
                addPiece(measureStart + offset, value);
            }
        }
        else {
            for (auto value : noteValuesFor((pieceEnd - time) * writtenPerReal)) {
                value.time /= writtenPerReal;
                addPiece(time, value);
                time += value.time;
            }
        }
        time = pieceEnd;
    }
}

}

// `length` is read as a binary number: each 1 bit is a note value, and a 1 bit right after another one is a dot,
// because a dot adds half of the value before it. So 3/4 is a dotted half, and 5/8 is a half and an eighth.
// A length that is not a sum of these values, as in a tuplet, loses what is left after the 128th.
std::vector<NoteValue> noteValuesFor(Fraction length)
{
    constexpr int MaxDots = 2;
    constexpr int BaseCount = std::ranges::size(NoteValueBases);

    std::vector<NoteValue> values;
    auto remaining = length;
    for (int i = 0; i < BaseCount; ++i) {
        auto [time, base] = NoteValueBases[i];
        if (remaining < time) {
            continue;
        }
        remaining -= time;

        int dots = 0;
        while (dots < MaxDots && i + 1 < BaseCount && NoteValueBases[i + 1].first <= remaining) {
            ++i;
            ++dots;
            time += NoteValueBases[i].first;
            remaining -= NoteValueBases[i].first;
        }
        values.push_back({time, base, dots});
    }
    return values;
}

std::optional<NoteValue> singleNoteValue(Fraction length)
{
    auto values = noteValuesFor(length);
    if (values.size() != 1 || values[0].time != length) {
        return std::nullopt;
    }
    return values[0];
}

std::map<int, std::vector<SpelledPiece>> spellVoice(const TimeTable &timeTable, const Voice &voice, int measureCount, bool fillEmptyMeasures)
{
    Pieces pieces;

    for (auto &[_, voiceEvent] : voice.events) {
        if (!voiceEvent->is<NoteEvent>()) {
            throw std::runtime_error("Unknown VoiceEvent");
        }
        addNoteEvent(pieces, timeTable, voice, std::static_pointer_cast<const NoteEvent>(voiceEvent));
    }

    for (int measureNumber = 1; measureNumber <= measureCount; ++measureNumber) {
        auto measureStart = timeTable.timeForMeasure(measureNumber);
        auto measureEnd = timeTable.timeForMeasure(measureNumber + 1);
        auto &measurePieces = pieces[measureNumber];

        if (measurePieces.empty() && !fillEmptyMeasures) {
            continue;
        }

        auto meter = meterAt(timeTable, measureStart);
        std::vector<SpelledPiece> rests;
        auto time = measureStart;
        for (auto &piece : measurePieces) {
            if (time < piece.time) {
                addGapRests(rests, voice, meter, time, piece.time, measureStart, measureEnd);
            }
            time = std::max(time, piece.time + piece.duration.time);
        }
        if (time < measureEnd) {
            addGapRests(rests, voice, meter, time, measureEnd, measureStart, measureEnd);
        }

        measurePieces.insert(measurePieces.end(), rests.begin(), rests.end());
        std::ranges::stable_sort(measurePieces, [](auto &a, auto &b) { return a.time < b.time; });
    }

    return pieces;
}
