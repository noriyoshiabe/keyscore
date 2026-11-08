#include "LayoutPlan.h"

#include "Document.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <memory>
#include <ranges>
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

// The note values that add up to `length`, the longest first.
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

// Adds the rests for the gap [begin, end) of a measure.
// Each rest is the longest one that fits and starts at a multiple of its own length from the start of the measure,
// so in 4/4 a gap from the second beat to the end is a quarter rest and a half rest, not a half rest and a quarter rest.
// This is not a split by beat, which comes later, and it does not know compound meters.
// A gap that is not a sum of these values stays partly empty.
void addRests(VoicePlan &voicePlan, Fraction begin, Fraction end, Fraction measureStart, Fraction measureEnd)
{
    // A whole rest stands for an empty measure, whatever the time signature.
    if (begin == measureStart && end == measureEnd) {
        voicePlan.rests.emplace_back(ID::zero(), begin, NoteValue{end - begin, NoteValueBase::whole, 0});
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
        voicePlan.rests.emplace_back(ID::zero(), time, NoteValue{base->first, base->second, 0});
        time += base->first;
    }
}

}

// Adds the rests for the gap [begin, end) inside a tuplet, in the note values written in the tuplet.
// They are found as by addRests, in written time from the start of the tuplet, and then scaled to real time.
void addTupletRests(VoicePlan &voicePlan, const TupletGroup &tuplet, Fraction begin, Fraction end)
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
        voicePlan.rests.emplace_back(ID::zero(), time, NoteValue{duration, base->second, 0});
        time += duration;
    }
}

// Adds the rests for the gap [begin, end) of a measure, in the values of the tuplets of the voice where the gap is inside one.
void addGapRests(VoicePlan &voicePlan, const Voice &voice, Fraction begin, Fraction end, Fraction measureStart, Fraction measureEnd)
{
    auto time = begin;
    while (time < end) {
        auto next = voice.tuplets.upper_bound(time);
        if (next != voice.tuplets.begin() && time < std::prev(next)->second->end()) {
            auto &tuplet = *std::prev(next)->second;
            auto until = std::min(end, tuplet.end());
            addTupletRests(voicePlan, tuplet, time, until);
            time = until;
            continue;
        }
        auto until = next == voice.tuplets.end() ? end : std::min(end, next->first);
        addRests(voicePlan, time, until, measureStart, measureEnd);
        time = until;
    }
}

LayoutPlan LayoutPlan::build(const Document &document)
{
    LayoutPlan plan;
    plan.allocateSlots(document);
    plan.assignMeasureEvents(document);
    plan.assignTimeEvents(document);
    plan.fillGaps(document);
    return plan;
}

void LayoutPlan::allocateSlots(const Document &document)
{
    for (auto measureIndex : std::views::iota(0, document.measureCount())) {
        auto &measurePlan = measures[measureIndex + 1];
        measurePlan.start = document.timeTable.timeForMeasure(measureIndex + 1);
        measurePlan.end = document.timeTable.timeForMeasure(measureIndex + 2);

        for (auto [partIndex, part] : util::enumerate(document.parts)) {
            auto &partPlan = measurePlan.parts[partIndex];

            for (auto [staffIndex, staff] : util::enumerate(part->staffs)) {
                auto &staffPlan = partPlan.staffs[staffIndex];
                staffPlan.staff = staff;

                for (auto [voiceIndex, _] : util::enumerate(staff->voices)) {
                    staffPlan.voices[voiceIndex] = VoicePlan{};
                }
            }
        }
    }
}

void LayoutPlan::assignMeasureEvents(const Document &document)
{
    std::map<int, std::shared_ptr<const TimeSignature>> timeSignatures;
    std::map<int, std::shared_ptr<const KeySignature>> keySignatures;
    std::map<int, std::shared_ptr<const Barline>> barlines;

    for (auto &[time, timeSignature] : document.timeTable.timeSignatures) {
        auto measureNumber = document.timeTable.measureForTime(time);
        timeSignatures[measureNumber] = timeSignature;
    }

    for (auto &[time, keySignature] : document.keySignatures) {
        if (Fraction::zero() < time) {
            keySignatures[document.timeTable.measureForTime(time)] = keySignature;
        }
    }

    for (auto &[time, barline] : document.barlines) {
        auto measureNumber = document.timeTable.measureForTime(time);
        barlines[measureNumber] = barline;
    }

    for (auto &[measureNumber, measure] : measures) {
        if (timeSignatures.contains(measureNumber)) {
            for (auto &[_, part] : measure.parts) {
                for (auto &[_, staff] : part.staffs) {
                    staff.timeSignature = timeSignatures[measureNumber];
                }
            }
        }

        if (keySignatures.contains(measureNumber)) {
            for (auto &[_, part] : measure.parts) {
                for (auto &[_, staff] : part.staffs) {
                    staff.keySignature = keySignatures[measureNumber];
                }
            }
        }

        if (barlines.contains(measureNumber)) {
            for (auto &[_, part] : measure.parts) {
                for (auto &[_, staff] : part.staffs) {
                    staff.barline = barlines[measureNumber];
                }
            }
        }
        else {
            auto barline = std::make_shared<Barline>();
            barline->time = document.timeTable.timeForMeasure(measureNumber + 1);
            barline->barline = BarlineType::regular;

            for (auto &[_, part] : measure.parts) {
                for (auto &[_, staff] : part.staffs) {
                    staff.barline = barline;
                }
            }
        }
    }
}

void LayoutPlan::assignTimeEvents(const Document &document)
{
    for (auto [partIndex, part] : util::enumerate(document.parts)) {
        for (auto [staffIndex, staff] : util::enumerate(part->staffs)) {
            for (auto &[time, clefEvent] : staff->clefEvents) {
                // A clef change at a barline is written before it, at the end of the measure before.
                // So a measure looks the same wherever the lines break, and the system header shows the clef at the start of a line.
                // The clef at the start of the piece is only in the system header.
                auto measureNumber = document.timeTable.measureForTime(time);
                if (time == document.timeTable.timeForMeasure(measureNumber)) {
                    if (measureNumber == 1) {
                        continue;
                    }
                    --measureNumber;
                }
                auto &staffPlan = measures[measureNumber].parts[partIndex].staffs[staffIndex];
                staffPlan.clefEvents.push_back(clefEvent);
            }

            for (auto [voiceIndex, voice] : util::enumerate(staff->voices)) {
                for (auto &[time, voiceEvent] : voice->events) {
                    if (voiceEvent->is<NoteEvent>()) {
                        assignNoteEvent(document, std::static_pointer_cast<const NoteEvent>(voiceEvent), partIndex, staffIndex, voiceIndex);
                    }
                    else {
                        throw std::runtime_error("Unknown VoiceEvent");
                    }
                }
            }
        }
    }
}

void LayoutPlan::assignNoteEvent(const Document &document, std::shared_ptr<const NoteEvent> noteEvent, int partIndex, int staffIndex, int voiceIndex)
{
    auto &timeTable = document.timeTable;

    NotePlan *previous = nullptr;
    auto addPiece = [&](Fraction time, const NoteValue &duration) {
        auto &voicePlan = measures[timeTable.measureForTime(time)].parts[partIndex].staffs[staffIndex].voices[voiceIndex];

        // A note event without notes is how DocumentParser stores a rest of MNX.
        if (noteEvent->notes.empty()) {
            voicePlan.rests.emplace_back(noteEvent->id, time, duration);
            return;
        }

        if (previous) {
            previous->tiedToNext = true;
        }
        previous = &voicePlan.notes.emplace_back(noteEvent, time, duration);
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
    auto &tuplets = document.parts[partIndex]->staffs[staffIndex]->voices[voiceIndex]->tuplets;
    if (auto it = tuplets.upper_bound(noteEvent->time); it != tuplets.begin() && noteEvent->time < std::prev(it)->second->end()) {
        writtenPerReal = Fraction(std::prev(it)->second->actual, std::prev(it)->second->normal);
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

void LayoutPlan::fillGaps(const Document &document)
{
    for (auto &[_, measure] : measures) {
        auto measureStart = measure.start;
        auto measureEnd = measure.end;

        for (auto [partIndex, part] : util::enumerate(document.parts)) {
            for (auto [staffIndex, staff] : util::enumerate(part->staffs)) {
                for (auto [voiceIndex, voice] : util::enumerate(staff->voices)) {
                    auto &voicePlan = measure.parts[partIndex].staffs[staffIndex].voices[voiceIndex];

                    std::vector<std::pair<Fraction, Fraction>> ranges;
                    for (auto &note : voicePlan.notes) {
                        ranges.emplace_back(note.time, note.time + note.duration.time);
                    }
                    for (auto &rest : voicePlan.rests) {
                        ranges.emplace_back(rest.time, rest.time + rest.duration.time);
                    }

                    // The first voice is always written. The others are only written where they have something to say.
                    if (ranges.empty() && voiceIndex != 0) {
                        continue;
                    }

                    std::ranges::sort(ranges);

                    auto time = measureStart;
                    for (auto &[begin, end] : ranges) {
                        if (time < begin) {
                            addGapRests(voicePlan, *voice, time, begin, measureStart, measureEnd);
                        }
                        time = std::max(time, end);
                    }
                    if (time < measureEnd) {
                        addGapRests(voicePlan, *voice, time, measureEnd, measureStart, measureEnd);
                    }
                }
            }
        }
    }
}
