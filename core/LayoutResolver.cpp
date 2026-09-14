#include "LayoutResolver.h"
#include "ViewContext.h"

void LayoutResolver::layout()
{
    buildTimeline();
    measureTimeline();

    std::println(stderr, "{}", *vc);
}

void LayoutResolver::buildTimeline()
{
    for (auto [partIndex, part] : util::enumerate(vc->document->parts)) {
        for (auto &[time, measureEvent] : part->measureEvents) {
            std::visit(util::overloaded {
                [&](const ClefEvent &clefEvent) {
                    vc->timeline[time].clefEvents.push_back(&clefEvent);
                },
            }, *measureEvent);
        }

        for (auto [voiceIndex, voice] : util::enumerate(part->voices)) {
            for (auto &[time, voiceEvent] : voice->events) {
                std::visit(util::overloaded {
                    [&](const NoteEvent &noteEvent) {
                        vc->timeline[time].noteEvents.push_back(&noteEvent);
                    },
                }, *voiceEvent);
            }
        }
    }
}

void LayoutResolver::measureTimeline()
{
    for (auto &[time, timeSlot] : vc->timeline) {
        measureTimeSlot(time, timeSlot);
    }
}

void LayoutResolver::measureTimeSlot(Fraction time, TimeSlot &timeSlot)
{
    float advanceClef = 0;
    float advanceTimeSignature = 0;
    float advanceVoice = 0;

    for (auto clefEvent : timeSlot.clefEvents) {
        float advance = 0;

        switch (clefEvent->sign) {
        case ClefSign::G:
            advance = vc->font->glyphs.at(GlyphID::gClef).advanceWidth;
            break;
        default:
            break;
        }

        advanceClef = std::max(advanceClef, advance);
    }

    for (auto noteEvent : timeSlot.noteEvents) {
        float advance = 0;

        switch (noteEvent->duration.base) {
        case NoteValueBase::whole:
            advance = vc->font->glyphs.at(GlyphID::noteheadWhole).advanceWidth;
            break;
        default:
            break;
        }

        advanceVoice = std::max(advanceVoice, advance);
    }

    auto it = vc->document->timeTable.timeSignatures.find(time);
    if (it != vc->document->timeTable.timeSignatures.end()) {
        float advanceCount = 0;
        float advanceUnit = 0;

        auto count = it->second->count;
        auto unit = it->second->unit;

        switch (count) {
        case 4:
            advanceCount = vc->font->glyphs.at(GlyphID::timeSig4).advanceWidth;
            break;
        }

        switch (unit) {
        case 4:
            advanceUnit = vc->font->glyphs.at(GlyphID::timeSig4).advanceWidth;
            break;
        }
        
        advanceTimeSignature = std::max(advanceCount, advanceUnit);
    }

    timeSlot.advanceClef = advanceClef;
    timeSlot.advanceVoice = advanceVoice;
    timeSlot.advanceTimeSignature = advanceTimeSignature;
}
