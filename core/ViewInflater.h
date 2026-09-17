#pragma once

#include "ViewContext.h"
#include "RootView.h"
#include "ObjectView.h"
#include "Plan.h"

class ViewInflater {
public:
    std::shared_ptr<ViewContext> vc;
    std::shared_ptr<RootView> rootView;

    void inflate(Plan &plan);

private:
    std::shared_ptr<MeasureView> inflateMeasureView(MeasurePlan &measurePlan);
    std::shared_ptr<TimeSignatureView> inflateTimeSignatureView(const TimeSignature *timeSignature);
    std::shared_ptr<BarlineView> inflateBarlineView(const Barline *barline);
    std::shared_ptr<StaffView> inflateStaffView(StaffPlan &staffPlan, MeasurePlan &measurePlan);
    std::shared_ptr<ClefEventView> inflateClefEventView(const ClefEvent *clefEvent);
    std::shared_ptr<NoteEventView> inflateNoteEventView(const NoteEvent *noteEvent);
    std::shared_ptr<NoteView> inflateNoteView(const Note *note);
};
