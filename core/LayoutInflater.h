#pragma once

#include "Document.h"
#include "Layout.h"
#include "LayoutCache.h"
#include "LayoutContext.h"
#include "LayoutPlan.h"
#include "Type.h"

#include <memory>
#include <string>

// The size of a page and the margin on all of its sides, in staff spaces.
struct PageFormat {
    Size size;
    float margin = 0;

    // A4 paper, 210 by 297 mm, with a staff space of 1.75 mm, so a staff is 7 mm high, and margins of 15 mm.
    // TODO: Let the user choose the paper and the staff size.
    static PageFormat a4();
};

class LayoutInflater {
public:
    // The space between two pages, which stand one under the other.
    static constexpr float PageGap = 2;

    std::shared_ptr<LayoutContext> ctx;

    std::shared_ptr<Layout> inflate(const PageFormat &pageFormat);

private:
    LayoutCache<MeasureLayout> measureLayoutCache;
    LayoutCache<SystemHeaderLayout> systemHeaderLayoutCache;

    // `atLineStart` leaves out a key change, which the system header shows at the start of a line.
    std::string measureLayoutKey(const MeasurePlan &measurePlan, bool atLineStart);
    std::string systemHeaderLayoutKey(Fraction time);
    std::shared_ptr<MeasureLayout> inflateMeasureLayout(const MeasurePlan &measurePlan, bool atLineStart);
    std::shared_ptr<SystemHeaderLayout> inflateSystemHeaderLayout(Fraction time);
    std::shared_ptr<SystemCourtesyLayout> inflateSystemCourtesyLayout(const MeasurePlan &measurePlan);
    // The naturals cancel the accidentals of `previousFifths` that the key signature does not have.
    std::shared_ptr<KeySignatureLayout> inflateKeySignatureLayout(const KeySignature &keySignature, int previousFifths, int b4Position, Fraction time);
    std::shared_ptr<TimeSignatureLayout> inflateTimeSignatureLayout(std::shared_ptr<const TimeSignature> timeSignature);
    std::shared_ptr<BarlineLayout> inflateBarlineLayout(std::shared_ptr<const Barline> barline, Fraction time);
    // Fills the row of a five-line staff or of a tab staff.
    void inflateStaffLayout(StaffLayout &layout, const StaffPlan &staffPlan, const MeasurePlan &measurePlan, bool atLineStart);
    void inflateTabStaffLayout(StaffLayout &layout, const StaffPlan &staffPlan, const MeasurePlan &measurePlan);
    void inflateTimeSignatureAndBarline(StaffLayout &layout, const StaffPlan &staffPlan, const MeasurePlan &measurePlan);
    std::shared_ptr<ClefEventLayout> inflateClefEventLayout(const ClefEvent &clefEvent, Fraction time);
    std::shared_ptr<NoteEventLayout> inflateNoteEventLayout(const NotePlan &notePlan, const Staff &staff, Fraction measureStart);
    std::shared_ptr<TabNoteEventLayout> inflateTabNoteEventLayout(const NotePlan &notePlan, int stringCount, Fraction measureStart);
    std::shared_ptr<RestLayout> inflateRestLayout(const RestPlan &restPlan, Fraction measureStart);
    std::shared_ptr<NoteLayout> inflateNoteLayout(std::shared_ptr<const Note> note, const NotePlan &notePlan, const Staff &staff);
};
