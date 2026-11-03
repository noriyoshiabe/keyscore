#include "LayoutPlan.h"

#include "Document.h"
#include "Util.h"

#include <map>
#include <memory>
#include <ranges>
#include <stdexcept>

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
    std::map<int, std::shared_ptr<const Barline>> barlines;

    for (auto &[time, timeSignature] : document.timeTable.timeSignatures) {
        auto measureNumber = document.timeTable.measureForTime(time);
        timeSignatures[measureNumber] = timeSignature;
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
                auto measureNumber = document.timeTable.measureForTime(time);
                auto &staffPlan = measures[measureNumber].parts[partIndex].staffs[staffIndex];
                staffPlan.clefEvents.push_back(clefEvent);
            }

            for (auto [voiceIndex, voice] : util::enumerate(staff->voices)) {
                for (auto &[time, voiceEvent] : voice->events) {
                    auto measureNumber = document.timeTable.measureForTime(time);

                    if (voiceEvent->is<NoteEvent>()) {
                        auto &voicePlan = measures[measureNumber].parts[partIndex].staffs[staffIndex].voices[voiceIndex];
                        voicePlan.notes.push_back({std::static_pointer_cast<const NoteEvent>(voiceEvent), voiceEvent->time, voiceEvent->duration});
                    }
                    else {
                        throw std::runtime_error("Unknown VoiceEvent");
                    }
                }
            }
        }
    }
}
