#include "LayoutInflater.h"

#include "ContextResolver.h"
#include "Document.h"
#include "Layout.h"
#include "LayoutAligner.h"
#include "LayoutDimensioner.h"
#include "LayoutPlan.h"
#include "Util.h"

#include <memory>

std::shared_ptr<Layout> LayoutInflater::inflate()
{
    util::debugln("{}", *ctx->document);

    auto plan = LayoutPlan::build(*ctx->document);

    util::debugln("{}", plan);

    auto layout = inflate(plan);

    LayoutAligner(ctx).process(*layout);
    LayoutDimensioner(ctx).process(*layout);

    util::debugln("{}", layout->description());

    return layout;
}

std::shared_ptr<Layout> LayoutInflater::inflate(const LayoutPlan &plan)
{
    auto layout = std::make_shared<Layout>();

    for (auto &[measureNumber, measurePlan] : plan.measures) {
        auto measmureLayout = inflateMeasureLayout(measurePlan);
        measmureLayout->parent = layout;
        measmureLayout->measureNumber = measureNumber;
        layout->children.push_back(measmureLayout);
    }

    return layout;
}

std::shared_ptr<MeasureLayout> LayoutInflater::inflateMeasureLayout(const MeasurePlan &measurePlan)
{
    auto layout = std::make_shared<MeasureLayout>();
    layout->ctx = ctx;

    for (auto &[partIndex, part] : measurePlan.parts) {
        for (auto &[staffIndex, staff] : part.staffs) {
            auto staffLayout = inflateStaffLayout(staff);
            staffLayout->parent = layout;
            staffLayout->partIndex = partIndex;
            staffLayout->staffIndex = staffIndex;
            layout->children.push_back(staffLayout);
        }
    }

    return layout;
}

std::shared_ptr<TimeSignatureLayout> LayoutInflater::inflateTimeSignatureLayout(std::shared_ptr<const TimeSignature> timeSignature)
{
    auto layout = std::make_shared<TimeSignatureLayout>(
        ctx->glyphForTimeSigN(timeSignature->count), ctx->glyphForTimeSigN(timeSignature->unit));
    layout->ctx = ctx;
    layout->timeSignature = timeSignature;
    return layout;
}

std::shared_ptr<BarlineLayout> LayoutInflater::inflateBarlineLayout(std::shared_ptr<const Barline> barline)
{
    auto layout = std::make_shared<BarlineLayout>();
    layout->ctx = ctx;
    layout->barline = barline;
    return layout;
}

std::shared_ptr<StaffLayout> LayoutInflater::inflateStaffLayout(const StaffPlan &staffPlan)
{
    auto layout = std::make_shared<StaffLayout>();
    layout->ctx = ctx;

    if (staffPlan.timeSignature) {
        auto timeSignatureLayout = inflateTimeSignatureLayout(staffPlan.timeSignature);
        timeSignatureLayout->parent = layout;
        layout->children.push_back(timeSignatureLayout);
    }

    if (staffPlan.barline) {
        auto barlineLayout = inflateBarlineLayout(staffPlan.barline);
        barlineLayout->parent = layout;
        layout->children.push_back(barlineLayout);
    }

    for (auto clefEvent : staffPlan.clefEvents) {
        auto clefEventLayout = inflateClefEventLayout(clefEvent);
        clefEventLayout->parent = layout;
        layout->children.push_back(clefEventLayout);
    }

    for (auto &[voiceIndex, voice] : staffPlan.voices) {
        for (auto noteEvent : voice.noteEvents) {
            auto noteEventLayout = inflateNoteEventLayout(noteEvent, *staffPlan.staff);
            noteEventLayout->parent = layout;
            noteEventLayout->voiceIndex = voiceIndex;
            layout->children.push_back(noteEventLayout);
        }
    }

    return layout;
}

std::shared_ptr<ClefEventLayout> LayoutInflater::inflateClefEventLayout(std::shared_ptr<const ClefEvent> clefEvent)
{
    auto layout = std::make_shared<ClefEventLayout>(ctx->glyphFor(clefEvent->sign));
    layout->ctx = ctx;
    layout->clefEvent = clefEvent;
    return layout;
}

std::shared_ptr<NoteEventLayout> LayoutInflater::inflateNoteEventLayout(std::shared_ptr<const NoteEvent> noteEvent, const Staff &staff)
{
    auto layout = std::make_shared<NoteEventLayout>();
    layout->ctx = ctx;
    layout->noteEvent = noteEvent;

    for (auto &note : noteEvent->notes) {
        auto noteLayout = inflateNoteLayout(note, noteEvent, staff);
        noteLayout->parent = layout;
        layout->children.push_back(noteLayout);
    }

    return layout;
}

std::shared_ptr<NoteLayout> LayoutInflater::inflateNoteLayout(std::shared_ptr<const Note> note, std::shared_ptr<const NoteEvent> noteEvent, const Staff &staff)
{
    auto layout = std::make_shared<NoteLayout>(ctx->glyphFor(noteEvent->duration.base));
    layout->ctx = ctx;
    layout->note = note;
    layout->staffPosition = ContextResolver(*ctx->document).staffPosition(staff, noteEvent->time, note->pitch);
    return layout;
}
