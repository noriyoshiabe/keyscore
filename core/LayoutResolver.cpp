#include "LayoutResolver.h"
#include "ViewContext.h"
#include "ObjectView.h"

void LayoutResolver::layout()
{
    buildTimeline();
    measureTimeline();

    std::println(stderr, "{}", *vc);

    rootView->children.push_back(inflateStaffView());
    rootView->measure();

    std::println(stderr, "{}", rootView->description());
}

void LayoutResolver::buildTimeline()
{
    for (auto [partIndex, part] : util::enumerate(vc->document->parts)) {
        for (auto &[time, clefEvent] : part->clefEvents) {
            vc->timeline[time].clefEvents.push_back(clefEvent.get());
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

    timeSlot.advanceClef = advanceClef;
    timeSlot.advanceVoice = advanceVoice;
}

std::shared_ptr<View> LayoutResolver::inflateStaffView()
{
    StaffView view;
    view.vc = vc;

    if (auto it = vc->document->parts[0]->clefEvents.find(Fraction::zero());
            it != vc->document->parts[0]->clefEvents.end()) {
        view.children.push_back(inflateClefEventView(it->second.get()));
    }

    if (auto it = vc->document->timeTable.timeSignatures.find(Fraction::zero());
            it != vc->document->timeTable.timeSignatures.end()) {
        view.children.push_back(inflateTimeSignatureView(it->second.get()));
    }

    view.children.push_back(inflateMeasureView(1));

    return std::make_shared<StaffView>(view);
}

std::shared_ptr<View> LayoutResolver::inflateClefEventView(const ClefEvent *event)
{
    ClefEventView view;
    view.vc = vc;
    view.ref = event;
    return std::make_shared<ClefEventView>(view);
}

std::shared_ptr<View> LayoutResolver::inflateTimeSignatureView(const TimeSignature *event)
{
    TimeSignatureView view;
    view.vc = vc;
    view.ref = event;
    return std::make_shared<TimeSignatureView>(view);
}

std::shared_ptr<View> LayoutResolver::inflateMeasureView(int measure)
{
    MeasureView view;
    view.vc = vc;

    auto timeStart = vc->document->timeTable.timeForMeasure(measure);
    auto timeEnd = vc->document->timeTable.timeForMeasure(measure + 1);

    auto range = std::ranges::subrange(vc->timeline.lower_bound(timeStart), vc->timeline.upper_bound(timeEnd));
    for (auto &[time, timeSlot] : range) {
        if (timeStart < time) {
            for (auto clefEvent : timeSlot.clefEvents) {
                view.children.push_back(inflateClefEventView(clefEvent));
            }
        }

        if (time < timeEnd) {
            for (auto noteEvent : timeSlot.noteEvents) {
                view.children.push_back(inflateNoteEventView(noteEvent));
            }
        }
    }

    return std::make_shared<MeasureView>(view);
}

std::shared_ptr<View> LayoutResolver::inflateNoteEventView(const NoteEvent *event)
{
    NoteEventView view;
    view.vc = vc;
    view.ref = event;
    return std::make_shared<NoteEventView>(view);
}
