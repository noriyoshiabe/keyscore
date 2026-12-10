#include "StringAssignment.h"

#include "Document.h"
#include "PitchSpelling.h"
#include "Type.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {

// The weights of the cost. They were found by trying chords and melodies by hand, and can change without a new decision record.
constexpr float SpanWeight = 2;
constexpr float HandWeight = 1;
constexpr float FretWeight = 0.25;

// The cost of the places of a chord.
// Open strings need no finger, so they cost nothing and do not widen the span.
float cost(const std::vector<std::optional<TabPosition>> &tabs, float handPosition)
{
    float total = 0;
    std::optional<int> lowest;
    std::optional<int> highest;
    for (auto &tab : tabs) {
        if (!tab || tab->fret == 0) {
            continue;
        }
        lowest = std::min(lowest.value_or(tab->fret), tab->fret);
        highest = std::max(highest.value_or(tab->fret), tab->fret);
        total += HandWeight * std::abs(static_cast<float>(tab->fret) - handPosition) + FretWeight * static_cast<float>(tab->fret);
    }
    if (lowest) {
        total += SpanWeight * static_cast<float>(*highest - *lowest);
    }
    return total;
}

// Tries every way to put the notes from `index` on on the strings that are left, and keeps the best in `best`.
// A way is better when it leaves fewer notes without a string, and then when it costs less.
class Search {
public:
    Search(const std::vector<Pitch> &tuning, const std::vector<StringNote> &notes, float handPosition)
        : tuning(tuning), notes(notes), handPosition(handPosition), usedStrings(tuning.size() + 1, false)
    {
        for (auto &note : notes) {
            tabs.push_back(note.keeps ? note.tab : std::nullopt);
            if (note.keeps && note.tab) {
                usedStrings[note.tab->string] = true;
            }
        }
    }

    std::vector<std::optional<TabPosition>> run()
    {
        visit(0, 0);
        return best;
    }

private:
    const std::vector<Pitch> &tuning;
    const std::vector<StringNote> &notes;
    float handPosition;
    // By string number, from 1.
    std::vector<bool> usedStrings;
    std::vector<std::optional<TabPosition>> tabs;

    std::vector<std::optional<TabPosition>> best;
    std::size_t bestUnplaced = std::numeric_limits<std::size_t>::max();
    float bestCost = std::numeric_limits<float>::max();

    void visit(std::size_t index, std::size_t unplaced)
    {
        // A chord with more notes than strings would try too many ways otherwise.
        if (bestUnplaced < unplaced) {
            return;
        }
        if (index == notes.size()) {
            auto total = cost(tabs, handPosition);
            if (unplaced < bestUnplaced || (unplaced == bestUnplaced && total < bestCost)) {
                best = tabs;
                bestUnplaced = unplaced;
                bestCost = total;
            }
            return;
        }
        if (notes[index].keeps) {
            visit(index + 1, unplaced);
            return;
        }

        for (int string = 1; string <= static_cast<int>(tuning.size()); ++string) {
            if (usedStrings[string]) {
                continue;
            }
            auto tab = tabPositionOn(tuning, string, notes[index].pitch);
            if (!tab) {
                continue;
            }
            usedStrings[string] = true;
            tabs[index] = tab;
            visit(index + 1, unplaced);
            tabs[index] = std::nullopt;
            usedStrings[string] = false;
        }
        visit(index + 1, unplaced + 1);
    }
};

}

std::optional<TabPosition> tabPositionOn(const std::vector<Pitch> &tuning, int string, const Pitch &pitch)
{
    if (string < 1 || static_cast<int>(tuning.size()) < string) {
        return std::nullopt;
    }
    auto fret = semitones(pitch) - semitones(tuning[string - 1]);
    if (fret < 0 || MaxFret < fret) {
        return std::nullopt;
    }
    return TabPosition{string, fret};
}

std::vector<std::optional<TabPosition>> assignStrings(const std::vector<Pitch> &tuning, const std::vector<StringNote> &notes, float handPosition)
{
    return Search(tuning, notes, handPosition).run();
}

float handPositionBefore(const Voice &voice, Fraction time)
{
    for (auto it = std::make_reverse_iterator(voice.events.lower_bound(time)); it != voice.events.rend(); ++it) {
        if (!it->second->is<NoteEvent>()) {
            continue;
        }
        std::optional<int> lowest;
        std::optional<int> highest;
        for (auto &note : it->second->as<NoteEvent>().notes) {
            if (note->tab && 0 < note->tab->fret) {
                lowest = std::min(lowest.value_or(note->tab->fret), note->tab->fret);
                highest = std::max(highest.value_or(note->tab->fret), note->tab->fret);
            }
        }
        if (lowest) {
            return static_cast<float>(*lowest + *highest) / 2;
        }
    }
    return 0;
}

std::vector<std::optional<TabPosition>> chooseStrings(const Voice &voice, Fraction time, const std::vector<std::shared_ptr<Note>> &notes, const std::function<bool(const Note &)> &keeps)
{
    auto staff = voice.parent.lock();
    auto part = staff ? staff->parent.lock() : nullptr;
    if (!part || part->tuning.empty()) {
        return {};
    }

    std::vector<StringNote> stringNotes;
    for (auto &note : notes) {
        stringNotes.push_back({note->pitch, keeps(*note), note->tab});
    }
    return assignStrings(part->tuning, stringNotes, handPositionBefore(voice, time));
}

std::optional<TabPosition> tabAfterPitchChange(const Note &note)
{
    auto noteEvent = note.parent.lock();
    auto voice = noteEvent ? noteEvent->parent.lock() : nullptr;
    auto staff = voice ? voice->parent.lock() : nullptr;
    auto part = staff ? staff->parent.lock() : nullptr;
    if (!part || part->tuning.empty()) {
        return std::nullopt;
    }
    if (note.tab) {
        if (auto tab = tabPositionOn(part->tuning, note.tab->string, note.pitch)) {
            return tab;
        }
    }

    auto tabs = chooseStrings(*voice, noteEvent->time, noteEvent->notes, [&](const Note &other) { return &other != &note; });
    auto index = std::ranges::find_if(noteEvent->notes, [&](auto &other) { return other.get() == &note; }) - noteEvent->notes.begin();
    return tabs[index];
}
