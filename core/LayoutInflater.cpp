#include "LayoutInflater.h"

#include "ContextResolver.h"
#include "Document.h"
#include "Layout.h"
#include "LayoutAligner.h"
#include "LayoutDimensioner.h"
#include "LayoutPlan.h"
#include "LayoutTieConnector.h"
#include "LineBreaker.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <cstdlib>
#include <format>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace {

// The distance between the top lines of two staves next to each other.
// TODO: Leave the room that the notes between the staves need.
constexpr float StaffDistance = 10;

constexpr float PageMargin = 2;
constexpr float PageGap = 2;

// FIXME: Stems and flags are drawn outside the bounding boxes, so they would be cut off at the top.
// Leave room for an up stem above each system until the layout includes them.
constexpr float StemRoom = 4;

// The space between the bounding boxes of two systems, which also holds the up stems of the lower one.
constexpr float SystemGap = StemRoom + 2;

// The staff positions of the accidentals of a key with `fifths`, from left to right, under a clef where B4 is at `b4Position`.
// In the treble clef the sharps are F5 C5 G5 D5 A4 E5 B4, and the flats B4 E5 A4 D5 G4 C5 F4.
// Other clefs move the same shape by the steps from the middle line to the nearest B, which is in -3 to 3.
// So the shape stays on the staff: it moves by -2 steps in the bass clef and by -1 in the alto clef.
// TODO: The tenor clef writes the sharps in another shape, which starts low.
std::vector<int> keySignatureStaffPositions(int fifths, int b4Position)
{
    static constexpr int Sharps[] = {4, 1, 5, 2, -1, 3, 0};
    static constexpr int Flats[] = {0, 3, -1, 2, -2, 1, -3};

    // ((b4Position mod 7) + 3) mod 7 - 3, with a mod that is never negative.
    int shift = (b4Position % 7 + 7 + 3) % 7 - 3;

    auto &shape = 0 < fifths ? Sharps : Flats;
    std::vector<int> positions;
    for (int i = 0; i < std::min(std::abs(fifths), 7); ++i) {
        positions.push_back(shape[i] + shift);
    }
    return positions;
}

void addStaff(std::shared_ptr<ColumnsLayout> columns, std::shared_ptr<StaffLayout> staff, int partIndex, int staffIndex)
{
    staff->parent = columns;
    staff->partIndex = partIndex;
    staff->staffIndex = staffIndex;
    staff->position = {0, -StaffDistance * static_cast<float>(columns->children.size())};
    columns->children.push_back(staff);
}

}

std::shared_ptr<Layout> LayoutInflater::inflate(Size pageSize)
{
    util::debugln("{}", *ctx->document);

    auto plan = LayoutPlan::build(*ctx->document);

    util::debugln("{}", plan);

    std::vector<std::shared_ptr<MeasureLayout>> measures;
    std::vector<std::shared_ptr<SystemHeaderLayout>> headers;
    std::vector<float> measureWidths;
    std::vector<float> headerWidths;
    for (auto &[measureNumber, measurePlan] : plan.measures) {
        auto key = measureLayoutKey(measurePlan);
        auto measureLayout = measureLayoutCache.take(key);
        if (!measureLayout) {
            measureLayout = inflateMeasureLayout(measurePlan);
            LayoutDimensioner().process(*measureLayout);
            LayoutAligner().process(*measureLayout);
        }
        measureLayoutCache.keep(key, measureLayout);
        measureLayout->measureNumber = measureNumber;
        measures.push_back(measureLayout);
        measureWidths.push_back(measureLayout->width());

        auto headerKey = systemHeaderLayoutKey(measurePlan.start);
        auto header = systemHeaderLayoutCache.take(headerKey);
        if (!header) {
            header = inflateSystemHeaderLayout(measurePlan.start);
            LayoutDimensioner().process(*header);
            LayoutAligner().process(*header);
        }
        systemHeaderLayoutCache.keep(headerKey, header);
        headers.push_back(header);
        headerWidths.push_back(header->width());
    }

    measureLayoutCache.endRun();
    systemHeaderLayoutCache.endRun();

    auto lineWidth = pageSize.width - PageMargin * 2;
    auto starts = LineBreaker::breakLines(measureWidths, headerWidths, lineWidth);

    auto layout = std::make_shared<Layout>();
    std::shared_ptr<PageLayout> page;
    float top = 0;
    auto addPage = [&]() {
        page = std::make_shared<PageLayout>();
        page->ctx = ctx;
        page->parent = layout;
        page->position = {0, -(pageSize.height + PageGap) * static_cast<float>(layout->children.size())};
        page->bBox = {{0, 0}, {pageSize.width, pageSize.height}};
        layout->children.push_back(page);
        top = pageSize.height - PageMargin - StemRoom;
    };
    addPage();

    std::vector<std::shared_ptr<SystemLayout>> systems;
    for (auto [line, start] : util::enumerate(starts)) {
        auto end = line + 1 < std::ssize(starts) ? starts[line + 1] : std::ssize(measures);

        auto system = std::make_shared<SystemLayout>();
        system->ctx = ctx;
        headers[start]->parent = system;
        system->children.push_back(headers[start]);
        for (auto i = start; i < end; ++i) {
            measures[i]->parent = system;
            system->children.push_back(measures[i]);
        }

        // The last line keeps its natural spacing, as engravers do.
        // A measure from the cache may still be stretched for the line it was in before.
        if (line + 1 < std::ssize(starts)) {
            system->justify(lineWidth);
        }
        else {
            for (auto &child : system->children) {
                child->as<ColumnsLayout>().placeColumns(1);
            }
        }
        system->arrange();

        // A system that does not fit goes to the next page, unless it is alone on its page.
        if (top - system->bBox.height() < PageMargin && !page->children.empty()) {
            addPage();
        }
        system->parent = page;
        system->position = {PageMargin, top - system->bBox.NE.y};
        top = system->position.y + system->bBox.SW.y - SystemGap;
        page->children.push_back(system);
        systems.push_back(system);
    }

    LayoutTieConnector().process(systems);

    util::debugln("{}", layout->description());

    return layout;
}

// Everything that inflateMeasureLayout copies into the layout, with the times from the start of the measure.
// The context at the start of the measure is in it as the staff positions that it gives the notes.
// A measure layout is reused whenever this key is the same, so it must change whenever the layout would.
// See docs/decisions/0019-measure-layout-cache.md.
std::string LayoutInflater::measureLayoutKey(const MeasurePlan &measurePlan)
{
    auto start = measurePlan.start;
    ContextResolver resolver(*ctx->document);

    std::string key;
    auto out = std::back_inserter(key);
    std::format_to(out, "measure {}\n", measurePlan.end - start);
    for (auto &[partIndex, part] : measurePlan.parts) {
        for (auto &[staffIndex, staff] : part.staffs) {
            std::format_to(out, "staff {} {}\n", partIndex, staffIndex);
            if (staff.timeSignature) {
                std::format_to(out, "time {} {}/{}\n", staff.timeSignature->id, staff.timeSignature->count, staff.timeSignature->unit);
            }
            if (staff.barline) {
                std::format_to(out, "barline {} {}\n", staff.barline->id, staff.barline->barline);
            }
            for (auto &clefEvent : staff.clefEvents) {
                std::format_to(out, "clef {} {} {} {}\n", clefEvent->id, clefEvent->sign, clefEvent->staffPosition, clefEvent->time - start);
            }
            for (auto &[voiceIndex, voice] : staff.voices) {
                std::format_to(out, "voice {}\n", voiceIndex);
                for (auto &note : voice.notes) {
                    std::format_to(out, "note {} {} {} {} {} {}", note.noteEvent->id, note.time - start, note.duration.time, note.duration.base, note.duration.dots, note.tiedToNext);
                    for (auto &n : note.noteEvent->notes) {
                        std::format_to(out, " {} {}", n->id, resolver.staffPosition(*staff.staff, note.time, n->pitch));
                    }
                    std::format_to(out, "\n");
                }
                for (auto &rest : voice.rests) {
                    std::format_to(out, "rest {} {} {} {} {}\n", rest.id, rest.time - start, rest.duration.time, rest.duration.base, rest.duration.dots);
                }
            }
        }
    }
    return key;
}

// Everything that inflateSystemHeaderLayout copies into the layout, as measureLayoutKey does for a measure.
std::string LayoutInflater::systemHeaderLayoutKey(Fraction time)
{
    ContextResolver resolver(*ctx->document);
    auto keySignature = resolver.keySignatureAt(time);

    std::string key;
    auto out = std::back_inserter(key);
    for (auto [partIndex, part] : util::enumerate(ctx->document->parts)) {
        for (auto [staffIndex, staff] : util::enumerate(part->staffs)) {
            auto clefEvent = resolver.clefAt(*staff, time);
            std::format_to(out, "staff {} {}\n", partIndex, staffIndex);
            std::format_to(out, "clef {} {} {}\n", clefEvent.id, clefEvent.sign, clefEvent.staffPosition);
            if (keySignature.fifths != 0) {
                std::format_to(out, "key {} {} {}\n", keySignature.id, keySignature.fifths, resolver.staffPosition(*staff, time, {0, 4, NoteStep::B}));
            }
        }
    }
    return key;
}

std::shared_ptr<MeasureLayout> LayoutInflater::inflateMeasureLayout(const MeasurePlan &measurePlan)
{
    auto layout = std::make_shared<MeasureLayout>();
    layout->ctx = ctx;

    for (auto &[partIndex, part] : measurePlan.parts) {
        for (auto &[staffIndex, staff] : part.staffs) {
            addStaff(layout, inflateStaffLayout(staff, measurePlan), partIndex, staffIndex);
        }
    }

    return layout;
}

std::shared_ptr<SystemHeaderLayout> LayoutInflater::inflateSystemHeaderLayout(Fraction time)
{
    auto layout = std::make_shared<SystemHeaderLayout>();
    layout->ctx = ctx;

    ContextResolver resolver(*ctx->document);
    for (auto [partIndex, part] : util::enumerate(ctx->document->parts)) {
        for (auto [staffIndex, staff] : util::enumerate(part->staffs)) {
            auto staffLayout = std::make_shared<StaffLayout>();
            staffLayout->ctx = ctx;

            auto clefEventLayout = inflateClefEventLayout(resolver.clefAt(*staff, time), Fraction::zero());
            clefEventLayout->parent = staffLayout;
            staffLayout->children.push_back(clefEventLayout);

            auto keySignature = resolver.keySignatureAt(time);
            if (keySignature.fifths != 0) {
                auto b4Position = resolver.staffPosition(*staff, time, {0, 4, NoteStep::B});
                auto keySignatureLayout = std::make_shared<KeySignatureLayout>(ctx->glyphForKeySignature(keySignature.fifths));
                keySignatureLayout->ctx = ctx;
                keySignatureLayout->id = keySignature.id;
                keySignatureLayout->time = Fraction::zero();
                keySignatureLayout->staffPositions = keySignatureStaffPositions(keySignature.fifths, b4Position);
                keySignatureLayout->parent = staffLayout;
                staffLayout->children.push_back(keySignatureLayout);
            }

            addStaff(layout, staffLayout, partIndex, staffIndex);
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

std::shared_ptr<BarlineLayout> LayoutInflater::inflateBarlineLayout(std::shared_ptr<const Barline> barline, Fraction time)
{
    auto layout = std::make_shared<BarlineLayout>();
    layout->ctx = ctx;
    layout->barline = barline;
    layout->time = time;
    return layout;
}

std::shared_ptr<StaffLayout> LayoutInflater::inflateStaffLayout(const StaffPlan &staffPlan, const MeasurePlan &measurePlan)
{
    auto start = measurePlan.start;

    auto layout = std::make_shared<StaffLayout>();
    layout->ctx = ctx;

    if (staffPlan.timeSignature) {
        auto timeSignatureLayout = inflateTimeSignatureLayout(staffPlan.timeSignature);
        timeSignatureLayout->parent = layout;
        layout->children.push_back(timeSignatureLayout);
    }

    if (staffPlan.barline) {
        auto barlineLayout = inflateBarlineLayout(staffPlan.barline, measurePlan.end - start);
        barlineLayout->parent = layout;
        layout->children.push_back(barlineLayout);
    }

    // TODO: Draw a clef change smaller, with the clef change glyphs of SMuFL.
    for (auto clefEvent : staffPlan.clefEvents) {
        auto clefEventLayout = inflateClefEventLayout(*clefEvent, clefEvent->time - start);
        clefEventLayout->parent = layout;
        layout->children.push_back(clefEventLayout);
    }

    for (auto &[voiceIndex, voice] : staffPlan.voices) {
        for (auto &notePlan : voice.notes) {
            auto noteEventLayout = inflateNoteEventLayout(notePlan, *staffPlan.staff, start);
            noteEventLayout->parent = layout;
            noteEventLayout->voiceIndex = voiceIndex;
            layout->children.push_back(noteEventLayout);
        }

        for (auto &restPlan : voice.rests) {
            auto restLayout = inflateRestLayout(restPlan, start);
            restLayout->parent = layout;
            layout->children.push_back(restLayout);
        }
    }

    return layout;
}

std::shared_ptr<ClefEventLayout> LayoutInflater::inflateClefEventLayout(const ClefEvent &clefEvent, Fraction time)
{
    auto layout = std::make_shared<ClefEventLayout>(ctx->glyphFor(clefEvent.sign));
    layout->ctx = ctx;
    layout->id = clefEvent.id;
    layout->time = time;
    layout->staffPosition = clefEvent.staffPosition;
    return layout;
}

std::shared_ptr<NoteEventLayout> LayoutInflater::inflateNoteEventLayout(const NotePlan &notePlan, const Staff &staff, Fraction measureStart)
{
    auto layout = std::make_shared<NoteEventLayout>();
    layout->ctx = ctx;
    layout->noteEvent = notePlan.noteEvent;
    layout->time = notePlan.time - measureStart;
    layout->duration = notePlan.duration;
    layout->tiedToNext = notePlan.tiedToNext;

    for (auto &note : notePlan.noteEvent->notes) {
        auto noteLayout = inflateNoteLayout(note, notePlan, staff);
        noteLayout->parent = layout;
        layout->children.push_back(noteLayout);
    }

    return layout;
}

std::shared_ptr<RestLayout> LayoutInflater::inflateRestLayout(const RestPlan &restPlan, Fraction measureStart)
{
    auto layout = std::make_shared<RestLayout>(ctx->glyphForRest(restPlan.duration.base));
    layout->ctx = ctx;
    layout->id = restPlan.id;
    layout->time = restPlan.time - measureStart;
    layout->duration = restPlan.duration;
    return layout;
}

std::shared_ptr<NoteLayout> LayoutInflater::inflateNoteLayout(std::shared_ptr<const Note> note, const NotePlan &notePlan, const Staff &staff)
{
    auto layout = std::make_shared<NoteLayout>(ctx->glyphFor(notePlan.duration.base));
    layout->ctx = ctx;
    layout->note = note;
    layout->staffPosition = ContextResolver(*ctx->document).staffPosition(staff, notePlan.time, note->pitch);
    return layout;
}
