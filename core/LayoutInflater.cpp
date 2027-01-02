#include "LayoutInflater.h"

#include "Beam.h"
#include "ContextResolver.h"
#include "Document.h"
#include "Layout.h"
#include "LayoutAligner.h"
#include "LayoutContext.h"
#include "LayoutDimensioner.h"
#include "LayoutPlan.h"
#include "LayoutSlurConnector.h"
#include "LayoutTieConnector.h"
#include "LayoutTupletConnector.h"
#include "LineBreaker.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <format>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

// The distance from the bottom line of a staff to the top line of the staff under it.
// TODO: Leave the room that the notes between the staves need.
constexpr float StaffGap = 6;
// The distance from the five-line staff to the tab staff under it, which belong together.
// It still leaves a staff space under the lowest note of a guitar, E3, which is written on the third ledger line under a treble staff.
constexpr float RowGap = 5;

// A system stands under the one before by both of these: the space between their bounding boxes,
// and the distance from the bottom line of the one before to the top line of the next, so that systems with little above and below their staves do not come close.
constexpr float SystemGap = 2;
constexpr float SystemLineGap = 8;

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

// The staff positions of the naturals that cancel the accidentals of the key `from` that the key `to` does not have.
// Sharps and flats are added in a fixed order, so a key with fewer of the same kind keeps the first ones of the old key.
// A change to C major, or between sharps and flats, cancels all of them.
std::vector<int> naturalStaffPositions(int from, int to, int b4Position)
{
    auto positions = keySignatureStaffPositions(from, b4Position);
    bool sameKind = (0 < from && 0 < to) || (from < 0 && to < 0);
    auto kept = sameKind ? std::min(std::abs(from), std::abs(to)) : 0;
    positions.erase(positions.begin(), positions.begin() + kept);
    return positions;
}

// Where B4 is on `staff` at `time`, which places the accidentals of a key signature.
int b4Position(const ContextResolver &resolver, const Staff &staff, Fraction time)
{
    return resolver.staffPosition(staff, time, {0, 4, NoteStep::B});
}

bool hasSigns(const KeySignatureLayout &keySignature)
{
    return !keySignature.naturalStaffPositions.empty() || !keySignature.staffPositions.empty();
}

bool hasKeyChange(const MeasurePlan &measurePlan)
{
    return std::ranges::any_of(measurePlan.parts, [](auto &part) {
        return std::ranges::any_of(part.second.staffs, [](auto &staff) { return staff.second.keySignature != nullptr; });
    });
}

int stringCountOf(const Staff &staff)
{
    auto part = staff.parent.lock();
    return part ? static_cast<int>(part->tuning.size()) : 0;
}

std::shared_ptr<StaffLayout> makeStaffLayout(std::shared_ptr<LayoutContext> ctx, const Staff &staff, StaffRow row, int rowIndex)
{
    auto layout = std::make_shared<StaffLayout>();
    layout->ctx = ctx;
    layout->row = row;
    layout->rowIndex = rowIndex;
    layout->stringCount = stringCountOf(staff);
    return layout;
}

// Each row stands StaffGap below the bottom line of the row above, or RowGap when both are rows of one staff.
void addStaff(std::shared_ptr<ColumnsLayout> columns, std::shared_ptr<StaffLayout> staff, int partIndex, int staffIndex)
{
    staff->parent = columns;
    staff->partIndex = partIndex;
    staff->staffIndex = staffIndex;
    if (!columns->children.empty()) {
        auto &above = columns->children.back()->as<StaffLayout>();
        auto gap = above.partIndex == partIndex && above.staffIndex == staffIndex ? RowGap : StaffGap;
        staff->position = {0, above.position.y + above.bottomLine() - gap - staff->topLine()};
    }
    columns->children.push_back(staff);
}

// Joins the note events of a voice, in order of time, with the beams that their plans give.
// A nullptr stands for a note event that the row does not show, and breaks the beam.
void addBeams(StaffLayout &staff, const std::vector<std::shared_ptr<StemmedLayout>> &noteEvents)
{
    std::vector<std::shared_ptr<StemmedLayout>> joined;
    for (std::size_t i = 0; i < noteEvents.size(); ++i) {
        if (noteEvents[i]) {
            joined.push_back(noteEvents[i]);
            if (0 < noteEvents[i]->beamsToNext && i + 1 < noteEvents.size() && noteEvents[i + 1]) {
                continue;
            }
        }
        if (1 < joined.size()) {
            auto beam = std::make_shared<Beam>(staff.ctx, joined);
            for (auto &member : joined) {
                member->beam = beam;
            }
            staff.beams.push_back(beam);
        }
        joined.clear();
    }
}

// Whether a note of the note event before in the voice is tied to `note`.
bool isTiedFromBefore(const NoteEvent &noteEvent, const Note &note)
{
    auto voice = noteEvent.parent.lock();
    if (!voice) {
        return false;
    }
    auto it = voice->events.lower_bound(noteEvent.time);
    if (it == voice->events.begin() || !std::prev(it)->second->is<NoteEvent>()) {
        return false;
    }
    return std::ranges::any_of(std::prev(it)->second->as<NoteEvent>().notes, [&](auto &before) { return before->tied && before->pitch == note.pitch; });
}

// The alter to write as an accidental before the note, or none when the key and the notes before it in the measure give it.
std::optional<int> writtenAlter(const ContextResolver &resolver, const Staff &staff, const NotePlan &notePlan, const Note &note)
{
    // A tie continues the note before, so its accidental holds over the barline.
    // That note is another piece of the same note event, or the note event before.
    if (notePlan.time != notePlan.noteEvent->time || isTiedFromBefore(*notePlan.noteEvent, note)) {
        return std::nullopt;
    }
    if (resolver.alterAt(staff, notePlan.time, note.pitch.step, note.pitch.octave) == note.pitch.alter) {
        return std::nullopt;
    }
    return note.pitch.alter;
}

// The names to draw for the parts, in score order: the full ones for the first system, and the short ones for the others.
// Parts with the same name are numbered, and a part alone in the piece shows no name.
std::vector<std::string> shownPartNames(const Document &document, bool inFirstSystem)
{
    std::vector<std::string> names(document.parts.size());
    if (document.parts.size() < 2) {
        return names;
    }

    std::map<std::string, int> counts;
    std::map<std::string, int> numbers;
    auto nameOf = [&](const Part &part) { return inFirstSystem ? part.name : part.shortName; };
    for (auto &part : document.parts) {
        ++counts[nameOf(*part)];
    }
    for (std::size_t i = 0; i < names.size(); ++i) {
        auto name = nameOf(*document.parts[i]);
        names[i] = name.empty() || counts[name] < 2 ? name : std::format("{} {}", name, ++numbers[name]);
    }
    return names;
}

// The starts of the parts next to the rows of `header`, in score order.
std::vector<PartStart> partStartsOf(const SystemHeaderLayout &header, const Document &document, bool inFirstSystem)
{
    std::vector<PartStart> partStarts;
    for (auto &name : shownPartNames(document, inFirstSystem)) {
        partStarts.push_back({.name = name});
    }
    for (auto &child : header.children) {
        auto &row = child->as<StaffLayout>();
        auto &partStart = partStarts.at(row.partIndex);
        if (row.staffIndex == 0 && row.rowIndex == 0) {
            partStart.top = row.position.y + row.topLine();
        }
        else {
            partStart.symbol = row.staffIndex == 0 ? PartSymbol::Bracket : PartSymbol::Brace;
        }
        partStart.bottom = row.position.y + row.bottomLine();
    }
    return partStarts;
}

}

PageFormat PageFormat::a4()
{
    constexpr float StaffSpace = 1.5;
    return {{210 / StaffSpace, 297 / StaffSpace}, 15 / StaffSpace};
}

std::shared_ptr<Layout> LayoutInflater::inflate(const PageFormat &pageFormat)
{
    util::debugln(util::debug_category::layout, "{}", *ctx->document);

    auto plan = LayoutPlan::build(*ctx->document);

    util::debugln(util::debug_category::layout, "{}", plan);

    auto measureLayoutFor = [&](const MeasurePlan &measurePlan, bool atLineStart) {
        auto key = measureLayoutKey(measurePlan, atLineStart);
        auto measureLayout = measureLayoutCache.take(key);
        if (!measureLayout) {
            measureLayout = inflateMeasureLayout(measurePlan, atLineStart);
            LayoutDimensioner().process(*measureLayout);
            LayoutAligner().process(*measureLayout);
        }
        measureLayoutCache.keep(key, measureLayout);
        return measureLayout;
    };

    // A measure with a key change has a second layout for the start of a line, where the system header shows the new key.
    // Every other measure uses one layout in both places.
    std::vector<std::shared_ptr<MeasureLayout>> measures;
    std::vector<std::shared_ptr<MeasureLayout>> measuresAtLineStart;
    std::vector<std::shared_ptr<SystemHeaderLayout>> headers;
    // The courtesy key signature at the end of a line before each measure, or nullptr.
    std::vector<std::shared_ptr<SystemCourtesyLayout>> courtesies;
    std::vector<LineBreaker::Measure> widths;
    for (auto &[measureNumber, measurePlan] : plan.measures) {
        auto measureLayout = measureLayoutFor(measurePlan, false);
        auto measureLayoutAtLineStart = hasKeyChange(measurePlan) ? measureLayoutFor(measurePlan, true) : measureLayout;
        measureLayout->measureNumber = measureNumber;
        measureLayoutAtLineStart->measureNumber = measureNumber;
        measures.push_back(measureLayout);
        measuresAtLineStart.push_back(measureLayoutAtLineStart);

        auto headerKey = systemHeaderLayoutKey(measurePlan.start);
        auto header = systemHeaderLayoutCache.take(headerKey);
        if (!header) {
            header = inflateSystemHeaderLayout(measurePlan.start);
            LayoutDimensioner().process(*header);
            LayoutAligner().process(*header);
        }
        systemHeaderLayoutCache.keep(headerKey, header);
        headers.push_back(header);

        // A courtesy key signature depends on the line break, and few measures need one, so it is not cached.
        auto courtesy = hasKeyChange(measurePlan) ? inflateSystemCourtesyLayout(measurePlan) : nullptr;
        if (courtesy) {
            LayoutDimensioner().process(*courtesy);
            LayoutAligner().process(*courtesy);
        }
        courtesies.push_back(courtesy);

        auto indent = SystemLayout::indentFor(*ctx, partStartsOf(*header, *ctx->document, measureNumber == 1));

        // A measure or a header from the cache may still be stretched for the line it was in before.
        widths.push_back({measureLayout->widthAt(1), measureLayoutAtLineStart->widthAt(1), indent + header->widthAt(1), courtesy ? courtesy->width() : 0});
    }

    measureLayoutCache.endRun();
    systemHeaderLayoutCache.endRun();

    auto [pageSize, pageMargin] = pageFormat;
    auto lineWidth = pageSize.width - pageMargin * 2;
    auto starts = LineBreaker::breakLines(widths, lineWidth);

    auto layout = std::make_shared<Layout>();
    std::shared_ptr<PageLayout> page;
    auto addPage = [&]() {
        page = std::make_shared<PageLayout>();
        page->ctx = ctx;
        page->parent = layout;
        page->position = {0, -(pageSize.height + PageGap) * static_cast<float>(layout->children.size())};
        page->bBox = {{0, 0}, {pageSize.width, pageSize.height}};
        layout->children.push_back(page);
    };

    std::vector<std::shared_ptr<SystemLayout>> systems;
    for (auto [line, start] : util::enumerate(starts)) {
        auto end = line + 1 < std::ssize(starts) ? starts[line + 1] : std::ssize(measures);

        auto system = std::make_shared<SystemLayout>();
        system->ctx = ctx;
        system->partStarts = partStartsOf(*headers[start], *ctx->document, start == 0);
        system->indent = SystemLayout::indentFor(*ctx, system->partStarts);
        headers[start]->parent = system;
        system->children.push_back(headers[start]);
        for (auto i = start; i < end; ++i) {
            auto &measure = i == start ? measuresAtLineStart[i] : measures[i];
            measure->parent = system;
            system->children.push_back(measure);
        }
        if (end < std::ssize(measures) && courtesies[end]) {
            courtesies[end]->parent = system;
            system->children.push_back(courtesies[end]);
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
        systems.push_back(system);
    }

    // The connectors work in the coordinates of the systems, so their ties, slurs and tuplet brackets can be in the boxes before the systems stand on pages.
    LayoutTieConnector().process(systems);
    LayoutSlurConnector().process(*ctx->document, systems);
    LayoutTupletConnector().process(*ctx->document, systems);

    addPage();
    // Where the bounding box and the top line of the next system may reach, or none at the top of a page.
    float boxTop = pageSize.height - pageMargin;
    std::optional<float> lineTop;
    for (auto &system : systems) {
        system->fitConnections();
        auto y = boxTop - system->bBox.NE.y;
        if (lineTop) {
            y = std::min(y, *lineTop - system->topLine());
        }

        // A system that does not fit goes to the next page, unless it is alone on its page.
        if (y + system->bBox.SW.y < pageMargin && !page->children.empty()) {
            addPage();
            boxTop = pageSize.height - pageMargin;
            lineTop.reset();
            y = boxTop - system->bBox.NE.y;
        }
        system->parent = page;
        system->position = {pageMargin, y};
        page->children.push_back(system);
        boxTop = y + system->bBox.SW.y - SystemGap;
        lineTop = y + system->bottomLine() - SystemLineGap;
    }

    // The pages stand downwards from the first, which starts at the origin.
    for (auto &child : layout->children) {
        layout->bBox |= child->bBox + child->position;
    }

    util::debugln(util::debug_category::layout, "{}", layout->description());

    return layout;
}

// Everything that inflateMeasureLayout copies into the layout, with the times from the start of the measure.
// The context at the start of the measure is in it as the staff positions that it gives the notes.
// A measure layout is reused whenever this key is the same, so it must change whenever the layout would.
// See docs/decisions/0019-measure-layout-cache.md.
std::string LayoutInflater::measureLayoutKey(const MeasurePlan &measurePlan, bool atLineStart)
{
    auto start = measurePlan.start;
    ContextResolver resolver(*ctx->document);

    std::string key;
    auto out = std::back_inserter(key);
    std::format_to(out, "measure {}\n", measurePlan.end - start);
    for (auto &[partIndex, part] : measurePlan.parts) {
        for (auto &[staffIndex, staff] : part.staffs) {
            std::format_to(out, "staff {} {} {} {}\n", partIndex, staffIndex, staff.staff->notation, stringCountOf(*staff.staff));
            if (staff.timeSignature) {
                std::format_to(out, "time {} {}/{}\n", staff.timeSignature->id, staff.timeSignature->count, staff.timeSignature->unit);
            }
            if (staff.keySignature) {
                if (atLineStart) {
                    std::format_to(out, "key in the header\n");
                }
                else {
                    auto time = staff.keySignature->time;
                    std::format_to(out, "key {} {} {} {} {}\n", staff.keySignature->id, resolver.fifthsBefore(time), staff.keySignature->fifths, time - start, b4Position(resolver, *staff.staff, time));
                }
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
                    std::format_to(out, "note {} {} {} {} {} {} {} {}", note.noteEvent->id, note.time - start, note.duration.time, note.duration.base, note.duration.dots, note.tiedToNext, note.beamsToNext, note.hookForward);
                    for (auto &n : note.noteEvent->notes) {
                        auto alter = writtenAlter(resolver, *staff.staff, note, *n);
                        std::format_to(out, " {} {} {} {}", n->id, resolver.staffPosition(*staff.staff, note.time, n->pitch), alter ? std::format("{}", *alter) : "-",
                                       n->tab ? std::format("{}/{}", n->tab->string, n->tab->fret) : "-");
                    }
                    std::format_to(out, "\n");
                }
                for (auto &rest : voice.rests) {
                    std::format_to(out, "rest {} {} {} {}\n", rest.time - start, rest.duration.time, rest.duration.base, rest.duration.dots);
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
            std::format_to(out, "staff {} {} {} {}\n", partIndex, staffIndex, staff->notation, stringCountOf(*staff));
            std::format_to(out, "clef {} {} {}\n", clefEvent.id, clefEvent.sign, clefEvent.staffPosition);
            if (keySignature.fifths != 0) {
                std::format_to(out, "key {} {} {}\n", keySignature.id, keySignature.fifths, b4Position(resolver, *staff, time));
            }
        }
    }
    return key;
}

std::shared_ptr<MeasureLayout> LayoutInflater::inflateMeasureLayout(const MeasurePlan &measurePlan, bool atLineStart)
{
    auto layout = std::make_shared<MeasureLayout>();
    layout->ctx = ctx;

    for (auto &[partIndex, part] : measurePlan.parts) {
        for (auto &[staffIndex, staff] : part.staffs) {
            for (auto [rowIndex, row] : util::enumerate(rowsOf(*staff.staff))) {
                auto staffLayout = makeStaffLayout(ctx, *staff.staff, row, static_cast<int>(rowIndex));
                switch (row) {
                case StaffRow::Standard:
                    inflateStaffLayout(*staffLayout, staff, measurePlan, atLineStart);
                    break;
                case StaffRow::Tab:
                    inflateTabStaffLayout(*staffLayout, staff, measurePlan);
                    break;
                }
                addStaff(layout, staffLayout, partIndex, staffIndex);
            }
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
            for (auto [rowIndex, row] : util::enumerate(rowsOf(*staff))) {
                auto staffLayout = makeStaffLayout(ctx, *staff, row, static_cast<int>(rowIndex));

                // A tab staff draws no key signature.
                if (row == StaffRow::Tab) {
                    auto tabClefLayout = std::make_shared<TabClefLayout>(ctx->glyphForTabClef(staffLayout->stringCount));
                    tabClefLayout->ctx = ctx;
                    tabClefLayout->parent = staffLayout;
                    staffLayout->children.push_back(tabClefLayout);
                    addStaff(layout, staffLayout, partIndex, staffIndex);
                    continue;
                }

                auto clefEventLayout = inflateClefEventLayout(resolver.clefAt(*staff, time), Fraction::zero());
                clefEventLayout->parent = staffLayout;
                staffLayout->children.push_back(clefEventLayout);

                auto keySignature = resolver.keySignatureAt(time);
                if (keySignature.fifths != 0) {
                    // A header shows the key in effect, and cancels nothing.
                    auto keySignatureLayout = inflateKeySignatureLayout(keySignature, keySignature.fifths, b4Position(resolver, *staff, time), Fraction::zero());
                    keySignatureLayout->parent = staffLayout;
                    staffLayout->children.push_back(keySignatureLayout);
                }

                addStaff(layout, staffLayout, partIndex, staffIndex);
            }
        }
    }

    return layout;
}

// Returns nullptr when the key change has nothing to draw.
std::shared_ptr<SystemCourtesyLayout> LayoutInflater::inflateSystemCourtesyLayout(const MeasurePlan &measurePlan)
{
    auto layout = std::make_shared<SystemCourtesyLayout>();
    layout->ctx = ctx;

    ContextResolver resolver(*ctx->document);
    for (auto &[partIndex, part] : measurePlan.parts) {
        for (auto &[staffIndex, staff] : part.staffs) {
            for (auto [rowIndex, row] : util::enumerate(rowsOf(*staff.staff))) {
                auto staffLayout = makeStaffLayout(ctx, *staff.staff, row, static_cast<int>(rowIndex));

                // A tab staff draws no key signature, and only its lines go on.
                if (row == StaffRow::Standard) {
                    auto time = staff.keySignature->time;
                    auto keySignatureLayout = inflateKeySignatureLayout(*staff.keySignature, resolver.fifthsBefore(time), b4Position(resolver, *staff.staff, time), Fraction::zero());
                    if (!hasSigns(*keySignatureLayout)) {
                        return nullptr;
                    }
                    keySignatureLayout->parent = staffLayout;
                    staffLayout->children.push_back(keySignatureLayout);
                }

                addStaff(layout, staffLayout, partIndex, staffIndex);
            }
        }
    }

    return layout;
}

std::shared_ptr<KeySignatureLayout> LayoutInflater::inflateKeySignatureLayout(const KeySignature &keySignature, int previousFifths, int b4Position, Fraction time)
{
    auto layout = std::make_shared<KeySignatureLayout>(ctx->glyphForKeySignature(keySignature.fifths));
    layout->ctx = ctx;
    layout->id = keySignature.id;
    layout->time = time;
    layout->naturalStaffPositions = naturalStaffPositions(previousFifths, keySignature.fifths, b4Position);
    layout->staffPositions = keySignatureStaffPositions(keySignature.fifths, b4Position);
    return layout;
}

std::shared_ptr<TimeSignatureLayout> LayoutInflater::inflateTimeSignatureLayout(std::shared_ptr<const TimeSignature> timeSignature)
{
    // TODO: Draw the common and cut time symbols when MNX asks for them with `display`.
    auto layout = std::make_shared<TimeSignatureLayout>();
    layout->countDigits = ctx->glyphsForTimeSigNumber(timeSignature->count);
    layout->unitDigits = ctx->glyphsForTimeSigNumber(timeSignature->unit);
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

void LayoutInflater::inflateStaffLayout(StaffLayout &layout, const StaffPlan &staffPlan, const MeasurePlan &measurePlan, bool atLineStart)
{
    auto start = measurePlan.start;
    inflateTimeSignatureAndBarline(layout, staffPlan, measurePlan);

    // A key change is written after the barline, at the start of its measure.
    // At the start of a line the system header shows it instead.
    if (staffPlan.keySignature && !atLineStart) {
        ContextResolver resolver(*ctx->document);
        auto time = staffPlan.keySignature->time;
        auto keySignatureLayout = inflateKeySignatureLayout(*staffPlan.keySignature, resolver.fifthsBefore(time), b4Position(resolver, *staffPlan.staff, time), time - start);
        // A change from C major to C major has nothing to draw.
        if (hasSigns(*keySignatureLayout)) {
            keySignatureLayout->parent = layout.weak_from_this();
            layout.children.push_back(keySignatureLayout);
        }
    }

    // TODO: Draw a clef change smaller, with the clef change glyphs of SMuFL.
    for (auto clefEvent : staffPlan.clefEvents) {
        auto clefEventLayout = inflateClefEventLayout(*clefEvent, clefEvent->time - start);
        clefEventLayout->parent = layout.weak_from_this();
        layout.children.push_back(clefEventLayout);
    }

    // Voice 1 is drawn in every measure, with rests where it is empty, so any other voice with events makes more than one.
    auto drawnVoices = std::ranges::count_if(staffPlan.voices, [](auto &pair) { return !pair.second.notes.empty() || !pair.second.rests.empty(); });
    for (auto &[voiceIndex, voice] : staffPlan.voices) {
        std::vector<std::shared_ptr<StemmedLayout>> noteEvents;
        for (auto &notePlan : voice.notes) {
            auto noteEventLayout = inflateNoteEventLayout(notePlan, *staffPlan.staff, start);
            noteEventLayout->parent = layout.weak_from_this();
            noteEventLayout->voiceIndex = voiceIndex;
            noteEventLayout->multipleVoices = 1 < drawnVoices;
            layout.children.push_back(noteEventLayout);
            noteEvents.push_back(noteEventLayout);
        }
        addBeams(layout, noteEvents);

        for (auto &restPlan : voice.rests) {
            auto restLayout = inflateRestLayout(restPlan, start);
            restLayout->fillsMeasure = restPlan.time == start && restPlan.duration.time == measurePlan.end - start;
            restLayout->parent = layout.weak_from_this();
            restLayout->voiceIndex = voiceIndex;
            layout.children.push_back(restLayout);
        }
    }
}

void LayoutInflater::inflateTabStaffLayout(StaffLayout &layout, const StaffPlan &staffPlan, const MeasurePlan &measurePlan)
{
    inflateTimeSignatureAndBarline(layout, staffPlan, measurePlan);

    // The notes and rests of all voices go on the one tab staff, and the voices have their stems on either side, as on the five-line staff.
    // TODO: Keep the rests of the voices apart when collisions between voices are handled.
    auto start = measurePlan.start;
    auto drawnVoices = std::ranges::count_if(staffPlan.voices, [](auto &pair) { return !pair.second.notes.empty() || !pair.second.rests.empty(); });
    for (auto &[voiceIndex, voice] : staffPlan.voices) {
        std::vector<std::shared_ptr<StemmedLayout>> noteEvents;
        for (auto &notePlan : voice.notes) {
            auto tabNoteEventLayout = inflateTabNoteEventLayout(notePlan, layout.stringCount, start);
            noteEvents.push_back(tabNoteEventLayout);
            if (tabNoteEventLayout) {
                tabNoteEventLayout->parent = layout.weak_from_this();
                tabNoteEventLayout->voiceIndex = voiceIndex;
                tabNoteEventLayout->multipleVoices = 1 < drawnVoices;
                layout.children.push_back(tabNoteEventLayout);
            }
        }
        addBeams(layout, noteEvents);

        for (auto &restPlan : voice.rests) {
            auto restLayout = inflateRestLayout(restPlan, start);
            restLayout->fillsMeasure = restPlan.time == start && restPlan.duration.time == measurePlan.end - start;
            restLayout->parent = layout.weak_from_this();
            restLayout->voiceIndex = voiceIndex;
            layout.children.push_back(restLayout);
        }
    }
}

void LayoutInflater::inflateTimeSignatureAndBarline(StaffLayout &layout, const StaffPlan &staffPlan, const MeasurePlan &measurePlan)
{
    if (staffPlan.timeSignature) {
        auto timeSignatureLayout = inflateTimeSignatureLayout(staffPlan.timeSignature);
        timeSignatureLayout->parent = layout.weak_from_this();
        layout.children.push_back(timeSignatureLayout);
    }

    if (staffPlan.barline) {
        auto barlineLayout = inflateBarlineLayout(staffPlan.barline, measurePlan.end - measurePlan.start);
        barlineLayout->parent = layout.weak_from_this();
        layout.children.push_back(barlineLayout);
    }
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
    layout->beamsToNext = notePlan.beamsToNext;
    layout->hookForward = notePlan.hookForward;

    for (auto &note : notePlan.noteEvent->notes) {
        auto noteLayout = inflateNoteLayout(note, notePlan, staff);
        noteLayout->parent = layout;
        layout->children.push_back(noteLayout);
    }

    return layout;
}

// Returns nullptr when no note of the event has a tab position on the strings, so the tab staff shows nothing for it.
std::shared_ptr<TabNoteEventLayout> LayoutInflater::inflateTabNoteEventLayout(const NotePlan &notePlan, int stringCount, Fraction measureStart)
{
    auto layout = std::make_shared<TabNoteEventLayout>();
    layout->ctx = ctx;
    layout->noteEvent = notePlan.noteEvent;
    layout->time = notePlan.time - measureStart;
    layout->duration = notePlan.duration;
    layout->beamsToNext = notePlan.beamsToNext;
    layout->hookForward = notePlan.hookForward;

    for (auto &note : notePlan.noteEvent->notes) {
        // A tuning can change after the tab positions were given, and then a string may be gone.
        if (!note->tab || stringCount < note->tab->string) {
            continue;
        }
        auto fretLayout = std::make_shared<FretLayout>();
        fretLayout->ctx = ctx;
        fretLayout->parent = layout;
        fretLayout->note = note;
        fretLayout->string = note->tab->string;
        fretLayout->digits = ctx->glyphsForFret(note->tab->fret);
        layout->children.push_back(fretLayout);
    }

    return layout->children.empty() ? nullptr : layout;
}

std::shared_ptr<RestLayout> LayoutInflater::inflateRestLayout(const RestPlan &restPlan, Fraction measureStart)
{
    auto layout = std::make_shared<RestLayout>(ctx->glyphForRest(restPlan.duration.base));
    layout->ctx = ctx;
    layout->time = restPlan.time - measureStart;
    layout->duration = restPlan.duration;
    return layout;
}

std::shared_ptr<NoteLayout> LayoutInflater::inflateNoteLayout(std::shared_ptr<const Note> note, const NotePlan &notePlan, const Staff &staff)
{
    auto layout = std::make_shared<NoteLayout>(ctx->glyphFor(notePlan.duration.base));
    layout->ctx = ctx;
    layout->note = note;
    auto resolver = ContextResolver(*ctx->document);
    layout->staffPosition = resolver.staffPosition(staff, notePlan.time, note->pitch);
    if (auto alter = writtenAlter(resolver, staff, notePlan, *note)) {
        layout->accidental = ctx->glyphForAccidental(*alter);
    }
    return layout;
}
