#include "LayoutPlan.h"

#include "Document.h"
#include "Util.h"

#include <map>
#include <ranges>
#include <variant>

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

        for (auto [partIndex, part] : util::enumerate(document.parts)) {
            auto &partPlan = measurePlan.parts[partIndex];

            auto staffIndex = 0; // TODO
            auto &staffPlan = partPlan.staffs[staffIndex];

            for (auto [voiceIndex, _] : util::enumerate(part->voices)) {
                staffPlan.voices[voiceIndex] = VoicePlan{};
            }
        }
    }
}

void LayoutPlan::assignMeasureEvents(const Document &document)
{
    std::map<int, const TimeSignature *> timeSignatures;
    std::map<int, const Barline *> barlines;

    for (auto &[time, timeSignature] : document.timeTable.timeSignatures) {
        auto measureNumber = document.timeTable.measureForTime(time);
        timeSignatures[measureNumber] = timeSignature.get();
    }

    for (auto &[time, barline] : document.barlines) {
        auto measureNumber = document.timeTable.measureForTime(time);
        barlines[measureNumber] = barline.get();
    }

    for (auto &[measureNumber, measure] : measures) {
        if (timeSignatures.contains(measureNumber)) {
            for (auto &[_, part] : measure.parts) {
                for (auto &[_, staff] : part.staffs) {
                    staff.timeSignature = timeSignatures[measureNumber];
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
    }
}

void LayoutPlan::assignTimeEvents(const Document &document)
{
    for (auto [partIndex, part] : util::enumerate(document.parts)) {
        const int staffIndex = 0; // TODO

        for (auto &[time, clefEvent] : part->clefEvents) {
            auto measureNumber = document.timeTable.measureForTime(time);
            auto &staff = measures[measureNumber].parts[partIndex].staffs[staffIndex];
            staff.clefEvents.push_back(clefEvent.get());
        }

        for (auto [voiceIndex, voice] : util::enumerate(part->voices)) {
            for (auto &[time, voiceEvent] : voice->events) {
                auto measureNumber = document.timeTable.measureForTime(time);

                std::visit(util::overloaded {
                    [&](const NoteEvent &noteEvent) {
                        auto &voice = measures[measureNumber].parts[partIndex].staffs[staffIndex].voices[voiceIndex];
                        voice.noteEvents.push_back(&noteEvent);
                    },
                }, *voiceEvent);
            }
        }
    }
}
