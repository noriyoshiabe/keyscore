#include "Plan.h"

Plan Plan::build(const Document &document)
{
    Plan plan;

    for (auto [partIndex, part] : util::enumerate(document.parts)) {
        const int staffIndex = 0; // TODO

        for (auto &[time, clefEvent] : part->clefEvents) {
            auto measureNumber = document.timeTable.measureForTime(time);
            auto timeInMeasure = document.timeTable.timeInMeasure(time);
            if (Fraction::zero() < time && Fraction::zero() == timeInMeasure) {
                --measureNumber;
            }

            auto &staff = plan.measures[measureNumber].parts[partIndex].staffs[staffIndex];

            staff.clefEvents.push_back(clefEvent.get());
        }

        for (auto [voiceIndex, voice] : util::enumerate(part->voices)) {
            for (auto &[time, voiceEvent] : voice->events) {
                auto measureNumber = document.timeTable.measureForTime(time);

                auto endTime = std::visit([&](const auto &e) { return time - e.duration.time; }, *voiceEvent);
                auto endTimeInMeasure = document.timeTable.timeInMeasure(endTime);
                auto measureNumberAtEnd = document.timeTable.measureForTime(endTime);
                auto shouldAppendNextMeasure = measureNumber < measureNumberAtEnd && Fraction::zero() < endTimeInMeasure;

                std::visit(util::overloaded {
                    [&](const NoteEvent &noteEvent) {
                        auto &voice = plan.measures[measureNumber].parts[partIndex].staffs[staffIndex].voices[voiceIndex];
                        voice.noteEvents.push_back(&noteEvent);

                        if (shouldAppendNextMeasure) {
                            auto &voice = plan.measures[measureNumberAtEnd].parts[partIndex].staffs[staffIndex].voices[voiceIndex];
                            voice.noteEvents.push_back(&noteEvent);
                        }
                    },
                }, *voiceEvent);
            }
        }
    }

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

    for (auto &[measureNumber, measure] : plan.measures) {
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

    return plan;
}
