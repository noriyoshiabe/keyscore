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
};
