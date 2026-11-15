#include "LayoutSlurConnector.h"

#include "Document.h"
#include "Layout.h"
#include "Type.h"

#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

// A note event where a slur meets it, and the offset of its staff in its system.
struct SlurEnd {
    SystemLayout *system;
    const NoteEventLayout *noteEvent;
    Point offset;

    Point point(bool above) const
    {
        return offset + noteEvent->slurPoint(above);
    }
};

bool goesAbove(const Voice &voice, const Slur &slur, const std::unordered_set<ID> &above)
{
    auto under = false;
    for (auto &[time, event] : voice.events) {
        under = under || event->id == slur.start;
        if (under && above.contains(event->id)) {
            return true;
        }
        if (event->id == slur.end) {
            break;
        }
    }
    return false;
}

}

void LayoutSlurConnector::process(const Document &document, const std::vector<std::shared_ptr<SystemLayout>> &systems)
{
    // A slur starts at the first piece of a note event and ends at the last.
    std::unordered_map<ID, SlurEnd> firstPieces;
    std::unordered_map<ID, SlurEnd> lastPieces;
    // The note events with a piece whose curves go above.
    std::unordered_set<ID> above;
    for (auto &system : systems) {
        for (auto &measure : system->children) {
            for (auto &staff : measure->children) {
                for (auto &child : staff->children) {
                    if (!child->is<NoteEventLayout>()) {
                        continue;
                    }
                    auto &noteEvent = child->as<NoteEventLayout>();
                    auto end = SlurEnd{system.get(), &noteEvent, measure->position + staff->position};
                    firstPieces.try_emplace(noteEvent.modelID(), end);
                    lastPieces.insert_or_assign(noteEvent.modelID(), end);
                    if (noteEvent.curvesAbove()) {
                        above.insert(noteEvent.modelID());
                    }
                }
            }
        }
    }

    for (auto &part : document.parts) {
        for (auto &staff : part->staffs) {
            for (auto &voice : staff->voices) {
                for (auto &slur : voice->slurs) {
                    // An end that is not laid out, such as a rest or a removed event, leaves the slur out.
                    auto start = firstPieces.find(slur->start);
                    auto end = lastPieces.find(slur->end);
                    if (start == firstPieces.end() || end == lastPieces.end()) {
                        continue;
                    }

                    // A slur goes below only when all the note events under it have their curves below.
                    // With one voice, these are the note events with their stems up, so a slur over mixed stems goes above them.
                    auto slurAbove = goesAbove(*voice, *slur, above);
                    auto *startSystem = start->second.system;
                    auto *endSystem = end->second.system;
                    auto from = start->second.point(slurAbove);
                    auto to = end->second.point(slurAbove);
                    if (startSystem == endSystem) {
                        startSystem->slurs.push_back({from, to, slurAbove});
                        continue;
                    }

                    // A slur over a line break is written in two halves, as a tie is.
                    // TODO: Draw the part in the lines between, for a slur over more than one line break.
                    startSystem->slurs.push_back({from, {startSystem->right(), from.y}, slurAbove});
                    endSystem->slurs.push_back({{endSystem->headerRight(), to.y}, to, slurAbove});
                }
            }
        }
    }
}
