#include "LayoutTieConnector.h"

#include "Layout.h"
#include "Type.h"
#include "Util.h"

#include <map>
#include <tuple>

namespace {

struct TieStart {
    const NoteEventLayout *noteEvent;
    // The origin of the note event, in the coordinates of the system.
    Point origin;
};

void connect(SystemLayout &system, const TieStart &start, const NoteEventLayout &end, Point endOrigin)
{
    for (auto [index, child] : util::enumerate(start.noteEvent->children)) {
        auto &from = child->as<NoteLayout>();
        auto &to = end.children[index]->as<NoteLayout>();
        system.ties.push_back({
            start.origin + from.origin() + from.tieStart(),
            endOrigin + to.origin() + to.tieEnd(),
        });
    }
}

}

void LayoutTieConnector::process(SystemLayout &system)
{
    std::map<std::tuple<int, int, int>, TieStart> starts;

    // TODO: Split the ties at the line breaks (roadmap step 5).
    for (auto &measure : system.children) {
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
                    connect(system, it->second, noteEvent, origin);
                    starts.erase(it);
                }

                if (noteEvent.tiedToNext) {
                    starts.insert_or_assign(key, TieStart{&noteEvent, origin});
                }
            }
        }
    }
}
