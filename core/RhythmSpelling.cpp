#include "RhythmSpelling.h"

#include "Document.h"
#include "Type.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <memory>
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

// Adds the rests for the gap [begin, end) of a measure.
// Each rest is the longest one that fits and starts at a multiple of its own length from the start of the measure,
// so in 4/4 a gap from the second beat to the end is a quarter rest and a half rest, not a half rest and a quarter rest.
// This is not a split by beat, which comes later, and it does not know compound meters.
// A gap that is not a sum of these values stays partly empty.
void addRests(std::vector<SpelledPiece> &pieces, Fraction begin, Fraction end, Fraction measureStart, Fraction measureEnd)
{
    // A whole rest stands for an empty measure, whatever the time signature.
    if (begin == measureStart && end == measureEnd) {
        pieces.push_back({begin, NoteValue{end - begin, NoteValueBase::whole, 0}, nullptr});
        return;
    }

    auto time = begin;
    while (time < end) {
        auto base = std::ranges::find_if(NoteValueBases, [&](auto &value) {
            return value.first <= Fraction(1, 1) && value.first <= end - time && ((time - measureStart) % value.first) == Fraction::zero();
        });
        if (base == std::ranges::end(NoteValueBases)) {
            return;
        }
        pieces.push_back({time, NoteValue{base->first, base->second, 0}, nullptr});
        time += base->first;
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
void addGapRests(std::vector<SpelledPiece> &pieces, const Voice &voice, Fraction begin, Fraction end, Fraction measureStart, Fraction measureEnd)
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
        addRests(pieces, time, until, measureStart, measureEnd);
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
    auto end = time + noteEvent->duration.time;

    // An event that fits in its measure stays as it was written. A TimeTable without time signatures has no barlines.
    if (timeTable.timeSignatures.empty() || end <= measureEnd(time)) {
        addPiece(time, noteEvent->duration);
        return;
    }

    // The pieces of a note in a tuplet take the note values written in the tuplet, scaled to real time.
    auto writtenPerReal = Fraction(1, 1);
    if (auto tuplet = voice.tupletAt(noteEvent->time)) {
        writtenPerReal = Fraction(tuplet->actual, tuplet->normal);
    }

    while (time < end) {
        auto pieceEnd = std::min(end, measureEnd(time));
        for (auto value : noteValuesFor((pieceEnd - time) * writtenPerReal)) {
            value.time /= writtenPerReal;
            addPiece(time, value);
            time += value.time;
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

        std::vector<SpelledPiece> rests;
        auto time = measureStart;
        for (auto &piece : measurePieces) {
            if (time < piece.time) {
                addGapRests(rests, voice, time, piece.time, measureStart, measureEnd);
            }
            time = std::max(time, piece.time + piece.duration.time);
        }
        if (time < measureEnd) {
            addGapRests(rests, voice, time, measureEnd, measureStart, measureEnd);
        }

        measurePieces.insert(measurePieces.end(), rests.begin(), rests.end());
        std::ranges::stable_sort(measurePieces, [](auto &a, auto &b) { return a.time < b.time; });
    }

    return pieces;
}
