#include "ViewInflater.h"
#include "Plan.h"

void ViewInflater::inflate(Plan &plan)
{
    for (auto &[measureNumber, measurePlan] : plan.measures) {
        auto measmureView = inflateMeasureView(measurePlan);
        measmureView->parent = rootView;
        measmureView->measureNumber = measureNumber;
        rootView->children.push_back(measmureView);
    }
}

std::shared_ptr<MeasureView> ViewInflater::inflateMeasureView(MeasurePlan &measurePlan)
{
    auto view = std::make_shared<MeasureView>();
    view->vc = vc;

    for (auto &[partIndex, part] : measurePlan.parts) {
        for (auto &[staffIndex, staff] : part.staffs) {
            auto staffView = inflateStaffView(staff, measurePlan);
            staffView->parent = view;
            staffView->partIndex = partIndex;
            staffView->staffIndex = staffIndex;
            view->children.push_back(staffView);
        }
    }

    return view;
}

std::shared_ptr<TimeSignatureView> ViewInflater::inflateTimeSignatureView(const TimeSignature *timeSignature)
{
    auto view = std::make_shared<TimeSignatureView>();
    view->vc = vc;
    view->timeSignature = timeSignature;
    return view;
}

std::shared_ptr<BarlineView> ViewInflater::inflateBarlineView(const Barline *barline)
{
    auto view = std::make_shared<BarlineView>();
    view->vc = vc;
    view->barline = barline;
    return view;
}

std::shared_ptr<StaffView> ViewInflater::inflateStaffView(StaffPlan &staffPlan, MeasurePlan &measurePlan)
{
    auto view = std::make_shared<StaffView>();
    view->vc = vc;

    if (measurePlan.timeSignature) {
        auto timeSignatureView = inflateTimeSignatureView(measurePlan.timeSignature);
        timeSignatureView->parent = view;
        view->children.push_back(timeSignatureView);
    }

    if (measurePlan.barline) {
        auto barlineView = inflateBarlineView(measurePlan.barline);
        barlineView->parent = view;
        view->children.push_back(barlineView);
    }

    for (auto clefEvent : staffPlan.clefEvents) {
        auto clefEventView = inflateClefEventView(clefEvent);
        clefEventView->parent = view;
        view->children.push_back(clefEventView);
    }

    for (auto &[voiceIndex, voice] : staffPlan.voices) {
        for (auto noteEvent : voice.noteEvents) {
            auto noteEventView = inflateNoteEventView(noteEvent);
            noteEventView->parent = view;
            noteEventView->voiceIndex = voiceIndex;
            view->children.push_back(noteEventView);
        }
    }

    return view;
}

std::shared_ptr<ClefEventView> ViewInflater::inflateClefEventView(const ClefEvent *clefEvent)
{
    auto view = std::make_shared<ClefEventView>();
    view->vc = vc;
    view->clefEvent = clefEvent;
    return view;
}

std::shared_ptr<NoteEventView> ViewInflater::inflateNoteEventView(const NoteEvent *noteEvent)
{
    auto view = std::make_shared<NoteEventView>();
    view->vc = vc;
    view->noteEvent = noteEvent;

    for (auto &note : noteEvent->notes) {
        auto noteView = inflateNoteView(note.get());
        noteView->parent = view;
        view->children.push_back(noteView);
    }

    return view;
}

std::shared_ptr<NoteView> ViewInflater::inflateNoteView(const Note *note)
{
    auto view = std::make_shared<NoteView>();
    view->vc = vc;
    view->note = note;
    return view;
}
