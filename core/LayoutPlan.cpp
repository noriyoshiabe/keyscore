#include "LayoutPlan.h"

#include "Beaming.h"
#include "Document.h"
#include "RhythmSpelling.h"
#include "Type.h"
#include "Util.h"

#include <iterator>
#include <map>
#include <memory>
#include <ranges>
#include <utility>
#include <vector>

LayoutPlan LayoutPlan::build(const Document &document)
{
    LayoutPlan plan;
    plan.allocateSlots(document);
    plan.assignMeasureEvents(document);
    plan.assignTimeEvents(document);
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
                // The first voice is always written. The others are only written where they have something to say.
                auto pieces = spellVoice(document.timeTable, *voice, document.measureCount(), voiceIndex == 0);
                for (auto &[measureNumber, measurePieces] : pieces) {
                    auto &voicePlan = measures[measureNumber].parts[partIndex].staffs[staffIndex].voices[voiceIndex];
                    for (auto &piece : measurePieces) {
                        if (!piece.noteEvent) {
                            voicePlan.rests.emplace_back(piece.time, piece.duration);
                        }
                        else {
                            voicePlan.notes.emplace_back(piece.noteEvent, piece.time, piece.duration, piece.tiedToNext);
                        }
                    }

                    // Without a time signature, there are no beats to show.
                    auto measureStart = document.timeTable.timeForMeasure(measureNumber);
                    auto timeSignature = document.timeTable.timeSignatures.upper_bound(measureStart);
                    if (timeSignature != document.timeTable.timeSignatures.begin()) {
                        joinWithBeams(voicePlan.notes, *voice, *std::prev(timeSignature)->second, measureStart);
                    }
                }
            }
        }
    }
}
