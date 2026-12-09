#include "LayoutTieConnector.h"

#include "Document.h"
#include "Layout.h"
#include "Type.h"

#include <map>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>

namespace {

// A tie that waits for the next note event of its voice.
struct TieStart {
    SystemLayout *system;
    const NoteLayout *note;
    // The origin of the note, in the coordinates of its system.
    Point origin;
    // A tie between pieces of one note ends on the same note. A tie in the document ends on the same pitch.
    bool toNextPiece;
    // The note event where the tie starts decides its side.
    bool above;
};

void connect(const TieStart &start, SystemLayout &endSystem, const NoteLayout &toNote, Point endOrigin)
{
    auto from = start.origin + start.note->tieStart(start.above);
    auto to = endOrigin + toNote.tieEnd(start.above);

    if (start.system == &endSystem) {
        endSystem.ties.push_back({from, to, start.above});
        return;
    }

    // A tie over a line break is written in two halves: to the end of the line, and from the header of the next line.
    start.system->ties.push_back({from, {start.system->right(), from.y}, start.above});
    endSystem.ties.push_back({{endSystem.headerRight(), to.y}, to, start.above});
}

bool ends(const TieStart &start, const NoteLayout &note)
{
    return start.toNextPiece ? start.note->note == note.note : start.note->note->pitch == note.note->pitch;
}

}

void LayoutTieConnector::process(const std::vector<std::shared_ptr<SystemLayout>> &systems)
{
    // The ties from the last note event of each voice, by part, staff and voice.
    std::map<std::tuple<int, int, int>, std::vector<TieStart>> starts;

    for (auto &system : systems) {
        for (auto &measure : system->children) {
            for (auto &staff : measure->children) {
                auto &staffLayout = staff->as<StaffLayout>();
                // The rests of a tab staff are the rests of the five-line staff again, and its ties are not drawn.
                if (staffLayout.row != StaffRow::Standard) {
                    continue;
                }

                for (auto &child : staff->children) {
                    // A rest ends the ties before it, which have no note to reach.
                    if (child->is<RestLayout>()) {
                        starts.erase({staffLayout.partIndex, staffLayout.staffIndex, child->as<RestLayout>().voiceIndex});
                        continue;
                    }
                    if (!child->is<NoteEventLayout>()) {
                        continue;
                    }

                    auto &noteEvent = child->as<NoteEventLayout>();
                    auto &voiceStarts = starts[{staffLayout.partIndex, staffLayout.staffIndex, noteEvent.voiceIndex}];
                    auto eventOrigin = measure->position + staff->position + noteEvent.origin();

                    std::vector<TieStart> nextStarts;
                    for (auto &grandchild : noteEvent.children) {
                        auto &note = grandchild->as<NoteLayout>();
                        auto origin = eventOrigin + note.origin();

                        for (auto &start : voiceStarts) {
                            if (ends(start, note)) {
                                connect(start, *system, note, origin);
                            }
                        }

                        if (noteEvent.tiedToNext || note.note->tied) {
                            nextStarts.push_back({system.get(), &note, origin, noteEvent.tiedToNext, noteEvent.curvesAbove()});
                        }
                    }
                    voiceStarts = std::move(nextStarts);
                }
            }
        }
    }
}
