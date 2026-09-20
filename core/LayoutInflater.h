#pragma once

#include "Document.h"
#include "Layout.h"
#include "LayoutContext.h"
#include "LayoutPlan.h"

#include <memory>

class LayoutInflater {
public:
    std::shared_ptr<LayoutContext> ctx;

    std::shared_ptr<Layout> inflate(const LayoutPlan &plan);

private:
    std::shared_ptr<MeasureLayout> inflateMeasureLayout(const MeasurePlan &measurePlan);
    std::shared_ptr<TimeSignatureLayout> inflateTimeSignatureLayout(const TimeSignature *timeSignature);
    std::shared_ptr<BarlineLayout> inflateBarlineLayout(const Barline *barline);
    std::shared_ptr<StaffLayout> inflateStaffLayout(const StaffPlan &staffPlan);
    std::shared_ptr<ClefEventLayout> inflateClefEventLayout(const ClefEvent *clefEvent);
    std::shared_ptr<NoteEventLayout> inflateNoteEventLayout(const NoteEvent *noteEvent);
    std::shared_ptr<NoteLayout> inflateNoteLayout(const Note *note, const NoteEvent *noteEvent);
};
