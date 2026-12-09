#include "LayoutTupletConnector.h"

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

// A note event or a rest of a voice, in the coordinates of its system.
struct Element {
    SystemLayout *system;
    Fraction time;
    float left;
    float right;
    float top;
};

// A bracket keeps clear of the staff and of the stems under it.
constexpr float Gap = 1;
constexpr float StaffTop = 3;

}

void LayoutTupletConnector::process(const Document &document, const std::vector<std::shared_ptr<SystemLayout>> &systems)
{
    std::map<std::tuple<int, int, int>, std::vector<Element>> elements;
    for (auto &system : systems) {
        for (auto &child : system->children) {
            if (!child->is<MeasureLayout>()) {
                continue;
            }
            auto &measure = child->as<MeasureLayout>();
            auto start = document.timeTable.timeForMeasure(measure.measureNumber);

            for (auto &staff : measure.children) {
                auto &staffLayout = staff->as<StaffLayout>();
                // TODO: Draw tuplet brackets on a tab staff, which come with beams there.
                if (staffLayout.row != StaffRow::Standard) {
                    continue;
                }
                auto offset = measure.position + staff->position;
                for (auto &element : staff->children) {
                    auto key = std::tuple(staffLayout.partIndex, staffLayout.staffIndex, 0);
                    Fraction time;
                    float top;
                    if (element->is<NoteEventLayout>()) {
                        auto &noteEvent = element->as<NoteEventLayout>();
                        std::get<2>(key) = noteEvent.voiceIndex;
                        time = noteEvent.time;
                        top = noteEvent.top();
                    }
                    else if (element->is<RestLayout>()) {
                        auto &rest = element->as<RestLayout>();
                        std::get<2>(key) = rest.voiceIndex;
                        time = rest.time;
                        top = rest.bBox.NE.y;
                    }
                    else {
                        continue;
                    }
                    elements[key].push_back({system.get(), start + time, offset.x + element->bBox.SW.x, offset.x + element->bBox.NE.x, offset.y + top});
                }
            }
        }
    }

    for (auto [partIndex, part] : util::enumerate(document.parts)) {
        for (auto [staffIndex, staff] : util::enumerate(part->staffs)) {
            for (auto [voiceIndex, voice] : util::enumerate(staff->voices)) {
                auto it = elements.find({static_cast<int>(partIndex), static_cast<int>(staffIndex), static_cast<int>(voiceIndex)});
                if (it == elements.end()) {
                    continue;
                }

                for (auto &[time, tuplet] : voice->tuplets) {
                    std::vector<Element> inside;
                    std::ranges::copy_if(it->second, std::back_inserter(inside), [&](auto &element) { return tuplet->time <= element.time && element.time < tuplet->end(); });
                    if (inside.empty()) {
                        continue;
                    }

                    // A bracket over a line break is written in parts, one in each system, with the number in the first.
                    // TODO: Put the number in the middle of the whole bracket.
                    std::vector<TupletBracket> parts;
                    std::vector<SystemLayout *> systemsOfParts;
                    for (auto &element : inside) {
                        if (systemsOfParts.empty() || systemsOfParts.back() != element.system) {
                            systemsOfParts.push_back(element.system);
                            parts.push_back({element.left, element.right, std::max(StaffTop, element.top), 0, false, false});
                            continue;
                        }
                        auto &part = parts.back();
                        part.left = std::min(part.left, element.left);
                        part.right = std::max(part.right, element.right);
                        part.y = std::max(part.y, element.top);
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
                        part.number = isFirst ? tuplet->actual : 0;
                        part.leftHook = isFirst;
                        part.rightHook = isLast;
                        partSystem->tuplets.push_back(part);
                    }
                }
            }
        }
    }
}
