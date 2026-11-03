#include "LayoutTieConnector.h"

#include "Layout.h"
#include "Type.h"
#include "Util.h"

#include <cstddef>
#include <map>
#include <tuple>

namespace {

struct TieStart {
    NoteEventLayout *noteEvent;
    float x;
};

void connect(const TieStart &start, const NoteEventLayout &end, float endX)
{
    for (auto [index, child] : util::enumerate(start.noteEvent->children)) {
        auto &from = child->as<NoteLayout>();
        auto &to = end.children[index]->as<NoteLayout>();
        from.tieEnd = Point(endX - start.x, (to.staffPosition - from.staffPosition) * 0.5);
    }
}

}

void LayoutTieConnector::process(Layout &layout)
{
    std::map<std::tuple<int, int, int>, TieStart> starts;

    // TODO: This relies on the measures standing side by side in one row, as RootView places them.
    // Move it to after the line is placed, and split the ties at the line breaks (roadmap step 5).
    float measureX = 0;
    for (auto &measure : layout.children) {
        for (auto &staff : measure->children) {
            auto &staffLayout = staff->as<StaffLayout>();

            for (auto &child : staff->children) {
                if (!child->is<NoteEventLayout>()) {
                    continue;
                }

                auto &noteEvent = child->as<NoteEventLayout>();
                auto key = std::tuple(staffLayout.partIndex, staffLayout.staffIndex, noteEvent.voiceIndex);
                auto x = measureX + noteEvent.alignment->x;

                auto it = starts.find(key);
                if (it != starts.end() && it->second.noteEvent->noteEvent == noteEvent.noteEvent) {
                    connect(it->second, noteEvent, x);
                    starts.erase(it);
                }

                if (noteEvent.tiedToNext) {
                    starts.insert_or_assign(key, TieStart{&noteEvent, x});
                }
            }
        }
        measureX += measure->as<MeasureLayout>().width();
    }
}
