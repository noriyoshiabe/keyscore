#pragma once

#include "ViewContext.h"
#include "RootView.h"

class LayoutResolver {
public:
    std::shared_ptr<ViewContext> vc;
    std::shared_ptr<RootView> rootView;

    void layout();

private:
    void buildTimeline();
    void measureTimeline();
    void measureTimeSlot(Fraction time, TimeSlot &timeSlot);

    std::shared_ptr<View> inflateStaffView();
    std::shared_ptr<View> inflateClefEventView(const ClefEvent *event);
    std::shared_ptr<View> inflateTimeSignatureView(const TimeSignature *event);
    std::shared_ptr<View> inflateMeasureView(int measure);
    std::shared_ptr<View> inflateNoteEventView(const NoteEvent *event);
};
