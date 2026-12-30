#include "LayoutTupletConnector.h"

#include "Beam.h"
#include "Document.h"
#include "Layout.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>

namespace {

// A note event or a rest of a voice on one row of its staff.
struct Element {
    SystemLayout *system;
    const StaffLayout *staff;
    // Of the staff in its system.
    Point offset;
    Fraction time;
    Fraction duration;
    BBox box;
    // The beam of a note event, or nullptr.
    std::shared_ptr<const Beam> beam;
};

using Elements = std::vector<Element>;
// By the part, the staff, the voice and the row.
using RowKey = std::tuple<int, int, int, StaffRow>;

// A bracket keeps clear of the staff and of the stems under it.
constexpr float Gap = 1;

std::map<RowKey, Elements> elementsByRow(const Document &document, const std::vector<std::shared_ptr<SystemLayout>> &systems)
{
    std::map<RowKey, Elements> elements;
    for (auto &system : systems) {
        for (auto &child : system->children) {
            if (!child->is<MeasureLayout>()) {
                continue;
            }
            auto &measure = child->as<MeasureLayout>();
            auto start = document.timeTable.timeForMeasure(measure.measureNumber);

            for (auto &staffChild : measure.children) {
                auto &staff = staffChild->as<StaffLayout>();
                auto offset = measure.position + staff.position;
                auto add = [&](int voiceIndex, const Layout &layout, Fraction time, const NoteValue &duration, std::shared_ptr<const Beam> beam) {
                    elements[{staff.partIndex, staff.staffIndex, voiceIndex, staff.row}].push_back(
                        {system.get(), &staff, offset, start + time, duration.time, layout.bBox + offset, std::move(beam)});
                };
                for (auto &element : staff.children) {
                    if (element->is<NoteEventLayout>() || element->is<TabNoteEventLayout>()) {
                        auto &noteEvent = element->as<StemmedLayout>();
                        add(noteEvent.voiceIndex, noteEvent, noteEvent.time, noteEvent.duration, noteEvent.beam.lock());
                    }
                    else if (element->is<RestLayout>()) {
                        auto &rest = element->as<RestLayout>();
                        add(rest.voiceIndex, rest, rest.time, rest.duration, nullptr);
                    }
                }
            }
        }
    }
    return elements;
}

// The beam that joins the whole tuplet and nothing else, or nullptr.
// A note that a tab staff does not show leaves a part of the tuplet without an element.
std::shared_ptr<const Beam> beamOf(const TupletGroup &tuplet, const Elements &inside)
{
    auto beam = inside.front().beam;
    if (!beam || beam->noteEvents.size() != inside.size() || !std::ranges::all_of(inside, [&](auto &element) { return element.beam == beam; })) {
        return nullptr;
    }
    Fraction length(0, 1);
    for (auto &element : inside) {
        length += element.duration;
    }
    return length == tuplet.duration ? beam : nullptr;
}

// The number alone, beyond the beam and outside the staff.
TupletBracket numberAtBeam(const Beam &beam, const Element &element, int number)
{
    constexpr float NumberGap = 0.4;

    auto left = beam.noteEvents.front()->stemPosition();
    auto right = beam.noteEvents.back()->stemPosition();
    auto beamY = beam.yAt((left + right) / 2);
    auto distance = NumberGap + element.system->tupletNumberSize(number).height / 2;
    auto y = beam.stemUp() ? std::max(beamY, element.staff->topLine()) + distance : std::min(beamY, element.staff->bottomLine()) - distance;
    return {element.offset.x + left, element.offset.x + right, element.offset.y + y, number, false, false, true};
}

// A bracket over a line break is written in parts, one in each system, with the number in the first.
// TODO: Put the number in the middle of the whole bracket.
void addBrackets(const Elements &inside, int number)
{
    std::vector<TupletBracket> parts;
    std::vector<SystemLayout *> systemsOfParts;
    for (auto &element : inside) {
        auto top = std::max(element.offset.y + element.staff->topLine(), element.box.NE.y);
        if (systemsOfParts.empty() || systemsOfParts.back() != element.system) {
            systemsOfParts.push_back(element.system);
            parts.push_back({element.box.SW.x, element.box.NE.x, top, 0, false, false});
            continue;
        }
        auto &part = parts.back();
        part.left = std::min(part.left, element.box.SW.x);
        part.right = std::max(part.right, element.box.NE.x);
        part.y = std::max(part.y, top);
    }

    for (auto [index, part] : util::enumerate(parts)) {
        auto *partSystem = systemsOfParts[index];
        auto isFirst = index == 0;
        auto isLast = std::cmp_equal(index + 1, parts.size());
        if (!isFirst) {
            part.left = partSystem->headerRight();
        }
        if (!isLast) {
            part.right = partSystem->right();
        }
        part.y += Gap;
        part.number = isFirst ? number : 0;
        part.leftHook = isFirst;
        part.rightHook = isLast;
        partSystem->tuplets.push_back(part);
    }
}

}

void LayoutTupletConnector::process(const Document &document, const std::vector<std::shared_ptr<SystemLayout>> &systems)
{
    for (auto &[key, elements] : elementsByRow(document, systems)) {
        auto [partIndex, staffIndex, voiceIndex, row] = key;
        auto &voice = document.parts[partIndex]->staffs[staffIndex]->voices[voiceIndex];
        for (auto &[time, tuplet] : voice->tuplets) {
            Elements inside;
            std::ranges::copy_if(elements, std::back_inserter(inside), [&](auto &element) { return tuplet->time <= element.time && element.time < tuplet->end(); });
            if (inside.empty()) {
                continue;
            }
            if (auto beam = beamOf(*tuplet, inside)) {
                auto &first = inside.front();
                first.system->tuplets.push_back(numberAtBeam(*beam, first, tuplet->actual));
                continue;
            }
            addBrackets(inside, tuplet->actual);
        }
    }
}
