#pragma once

#include "Document.h"
#include "Layout.h"
#include "LayoutCache.h"
#include "LayoutContext.h"
#include "LayoutPlan.h"
#include "Type.h"

#include <memory>
#include <string>

class LayoutInflater {
public:
    std::shared_ptr<LayoutContext> ctx;

    std::shared_ptr<Layout> inflate(Size pageSize);

private:
    LayoutCache<MeasureLayout> measureLayoutCache;
    LayoutCache<SystemHeaderLayout> systemHeaderLayoutCache;

    std::string measureLayoutKey(const MeasurePlan &measurePlan);
    std::string systemHeaderLayoutKey(Fraction time);
    std::shared_ptr<MeasureLayout> inflateMeasureLayout(const MeasurePlan &measurePlan);
    std::shared_ptr<SystemHeaderLayout> inflateSystemHeaderLayout(Fraction time);
    std::shared_ptr<TimeSignatureLayout> inflateTimeSignatureLayout(std::shared_ptr<const TimeSignature> timeSignature);
    std::shared_ptr<BarlineLayout> inflateBarlineLayout(std::shared_ptr<const Barline> barline, Fraction time);
    std::shared_ptr<StaffLayout> inflateStaffLayout(const StaffPlan &staffPlan, const MeasurePlan &measurePlan);
    std::shared_ptr<ClefEventLayout> inflateClefEventLayout(const ClefEvent &clefEvent, Fraction time);
    std::shared_ptr<NoteEventLayout> inflateNoteEventLayout(const NotePlan &notePlan, const Staff &staff, Fraction measureStart);
    std::shared_ptr<RestLayout> inflateRestLayout(const RestPlan &restPlan, Fraction measureStart);
    std::shared_ptr<NoteLayout> inflateNoteLayout(std::shared_ptr<const Note> note, const NotePlan &notePlan, const Staff &staff);
};
