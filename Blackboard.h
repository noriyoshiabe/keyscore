#pragma once

#include "Document.h"
#include "MusicFont.h"
#include "Type.h"

using EventRef = std::variant<
    const ClefEvent *,
    const NoteEvent *
>;

struct Element {
    EventRef event;
    int partIndex;
    int voiceIndex;
};

struct TimeSlot {
    Fraction time;
    std::vector<Element> elements;
};

struct Blackboard {
    std::map<Fraction, TimeSlot> timeline;

    static Blackboard build(const Document &document, const MusicFont &font);
    std::string description();

private:
    void buildTimeline(const Document &document);

    Element toElement(const MeasureEvent *measureEvent, int partIndex);
    Element toElement(const ClefEvent *clefEvent, int partIndex);
    Element toElement(const VoiceEvent *voiceEvent, int partIndex, int voiceIndex);
    Element toElement(const NoteEvent *noteEvent, int partIndex, int voiceIndex);
};
