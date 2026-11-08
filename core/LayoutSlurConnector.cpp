#include "LayoutSlurConnector.h"

#include "Document.h"
#include "Layout.h"
#include "Type.h"

#include <algorithm>
#include <memory>
#include <unordered_map>
#include <vector>

namespace {

// Where a slur meets a note event, in the coordinates of its system.
struct SlurEnd {
    SystemLayout *system;
    Point point;
};

// Stems are always up for now, so a slur goes below the lowest notehead.
// TODO: Put the slur above when the stems are down.
Point slurPoint(const NoteEventLayout &noteEvent)
{
    constexpr float Gap = 0.25;

    auto lowest = std::ranges::min(noteEvent.children, {}, [](auto &child) { return child->template as<NoteLayout>().staffPosition; });
    auto &note = lowest->as<NoteLayout>();
    auto &glyph = note.glyph.bBox;
    return noteEvent.origin() + note.origin() + Point(glyph.SW.x + glyph.width() / 2, glyph.SW.y - Gap);
}

}

void LayoutSlurConnector::process(const Document &document, const std::vector<std::shared_ptr<SystemLayout>> &systems)
{
    // A slur starts at the first piece of a note event and ends at the last.
    std::unordered_map<ID, SlurEnd> firstPieces;
    std::unordered_map<ID, SlurEnd> lastPieces;
    for (auto &system : systems) {
        for (auto &measure : system->children) {
            for (auto &staff : measure->children) {
                for (auto &child : staff->children) {
                    if (!child->is<NoteEventLayout>()) {
                        continue;
                    }
                    auto &noteEvent = child->as<NoteEventLayout>();
                    auto end = SlurEnd{system.get(), measure->position + staff->position + slurPoint(noteEvent)};
                    firstPieces.try_emplace(noteEvent.modelID(), end);
                    lastPieces.insert_or_assign(noteEvent.modelID(), end);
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

                    auto &[startSystem, from] = start->second;
                    auto &[endSystem, to] = end->second;
                    if (startSystem == endSystem) {
                        startSystem->slurs.push_back({from, to});
                        continue;
                    }

                    // A slur over a line break is written in two halves, as a tie is.
                    // TODO: Draw the part in the lines between, for a slur over more than one line break.
                    startSystem->slurs.push_back({from, {startSystem->right(), from.y}});
                    endSystem->slurs.push_back({{endSystem->headerRight(), to.y}, to});
                }
            }
        }
    }
}
