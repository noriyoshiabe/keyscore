#include "Blackboard.h"
#include "BlackboardDescriber.h"
#include "Document.h"
#include "MusicFont.h"
#include "Util.h"

#include <ranges>
#include <variant>

Blackboard Blackboard::build(const Document &document, const MusicFont &font)
{
    Blackboard blackboard;
    blackboard.buildTimeline(document);

    std::println(stderr, "{}", blackboard.description());

    return std::move(blackboard);
}

std::string Blackboard::description()
{
    return BlackboardDescriber::describe(*this);
}

void Blackboard::buildTimeline(const Document &document)
{
    for (auto [partIndex, part] : util::enumerate(document.parts)) {
        for (auto &[time, measureEvent] : part->measureEvents) {
            timeline[time].elements.push_back(toElement(measureEvent.get(), partIndex));
        }

        for (auto [voiceIndex, voice] : util::enumerate(part->voices)) {
            for (auto &[time, voiceEvent] : voice->events) {
                timeline[time].elements.push_back(toElement(voiceEvent.get(), partIndex, voiceIndex));
            }
        }
    }
}

Element Blackboard::toElement(const MeasureEvent *measureEvent, int partIndex)
{
    Element element;

    std::visit(util::overloaded {
        [&](const ClefEvent &clefEvent) {
            element = toElement(&clefEvent, partIndex);
        },
    }, *measureEvent);

    return element;
}

Element Blackboard::toElement(const ClefEvent *clefEvent, int partIndex)
{
    Element element;
    element.event = clefEvent;
    element.partIndex = partIndex;
    element.voiceIndex = -1;
    return element;
}

Element Blackboard::toElement(const VoiceEvent *voiceEvent, int partIndex, int voiceIndex)
{
    Element element;

    std::visit(util::overloaded {
        [&](const NoteEvent &noteEvent) {
            element = toElement(&noteEvent, partIndex, voiceIndex);
        },
    }, *voiceEvent);

    return element;
}

Element Blackboard::toElement(const NoteEvent *noteEvent, int partIndex, int voiceIndex)
{
    Element element;
    element.event = noteEvent;
    element.partIndex = partIndex;
    element.voiceIndex = voiceIndex;
    return element;
}
