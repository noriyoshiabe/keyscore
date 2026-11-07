#include "LayoutTieConnector.h"

#include "Layout.h"
#include "Type.h"
#include "Util.h"

#include <map>
#include <memory>
#include <tuple>
#include <vector>

namespace {

struct TieStart {
    SystemLayout *system;
    const NoteEventLayout *noteEvent;
    // The origin of the note event, in the coordinates of its system.
    Point origin;
};

void connect(const TieStart &start, SystemLayout &endSystem, const NoteEventLayout &end, Point endOrigin)
{
    for (auto [index, child] : util::enumerate(start.noteEvent->children)) {
        auto &fromNote = child->as<NoteLayout>();
        auto &toNote = end.children[index]->as<NoteLayout>();
        auto from = start.origin + fromNote.origin() + fromNote.tieStart();
        auto to = endOrigin + toNote.origin() + toNote.tieEnd();

        if (start.system == &endSystem) {
            endSystem.ties.push_back({from, to});
            continue;
        }

        // A tie over a line break is written in two halves: to the end of the line, and from the header of the next line.
        start.system->ties.push_back({from, {start.system->right(), from.y}});
        endSystem.ties.push_back({{endSystem.headerRight(), to.y}, to});
    }
}

}

void LayoutTieConnector::process(const std::vector<std::shared_ptr<SystemLayout>> &systems)
{
    std::map<std::tuple<int, int, int>, TieStart> starts;

    for (auto &system : systems) {
        for (auto &measure : system->children) {
            for (auto &staff : measure->children) {
                auto &staffLayout = staff->as<StaffLayout>();

                for (auto &child : staff->children) {
                    if (!child->is<NoteEventLayout>()) {
                        continue;
                    }

                    auto &noteEvent = child->as<NoteEventLayout>();
                    auto key = std::tuple(staffLayout.partIndex, staffLayout.staffIndex, noteEvent.voiceIndex);
                    auto origin = measure->position + staff->position + noteEvent.origin();

                    auto it = starts.find(key);
                    if (it != starts.end() && it->second.noteEvent->noteEvent == noteEvent.noteEvent) {
                        connect(it->second, *system, noteEvent, origin);
                        starts.erase(it);
                    }

                    if (noteEvent.tiedToNext) {
                        starts.insert_or_assign(key, TieStart{system.get(), &noteEvent, origin});
                    }
                }
            }
        }
    }
}
