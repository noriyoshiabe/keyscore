#include "LayoutSlurConnector.h"

#include "Document.h"
#include "Layout.h"
#include "Type.h"

#include <memory>
#include <unordered_map>
#include <vector>

namespace {

// Where a slur meets a note event, in the coordinates of its system.
struct SlurEnd {
    SystemLayout *system;
    Point point;
};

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
                    auto end = SlurEnd{system.get(), measure->position + staff->position + noteEvent.slurPoint()};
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
