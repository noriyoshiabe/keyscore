#include "Document.h"

#include "DocumentParser.h"
#include "DocumentWriter.h"
#include "Type.h"

#include <algorithm>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

Fraction TimeTable::timeForMeasure(int measure) const
{
    if (measure <= 1 || timeSignatures.empty()) {
        return Fraction::zero();
    }

    auto currentMeasure = 1;
    auto currentTime = Fraction::zero();

    auto it = timeSignatures.begin();

    while (it != timeSignatures.end()) {
        auto measureLength = Fraction(it->second->count, it->second->unit);

        auto itNext = std::next(it);

        if (itNext == timeSignatures.end()) {
            int remainingMeasures = measure - currentMeasure;
            return currentTime + measureLength * Fraction(remainingMeasures, 1);
        }

        auto nextChangeTime = itNext->first;
        auto timeWindow = nextChangeTime - currentTime;
        auto measuresInCurrentTS = (timeWindow / measureLength).toInteger();

        if (measure <= currentMeasure + measuresInCurrentTS) {
            auto diff = measure - currentMeasure;
            return currentTime + measureLength * Fraction(diff, 1);
        }

        currentTime += measureLength * Fraction(measuresInCurrentTS, 1);
        currentMeasure += measuresInCurrentTS;

        it = itNext;
    }

    throw std::runtime_error("should never reach here.");
}

int TimeTable::measureForTime(Fraction time) const
{
    if (time <= Fraction::zero() || timeSignatures.empty()) {
        return 1;
    }

    auto currentMeasure = 1;
    auto currentTime = Fraction::zero();

    auto it = timeSignatures.begin();

    while (it != timeSignatures.end()) {
        auto measureLength = Fraction(it->second->count, it->second->unit);

        auto itNext = std::next(it);

        if (itNext == timeSignatures.end()) {
            auto timeFromWindowStart = time - currentTime;
            auto pastMeasures = (timeFromWindowStart / measureLength).toInteger();
            return currentMeasure + pastMeasures;
        }

        auto nextChangeTime = itNext->first;

        if (time < nextChangeTime) {
            auto timeFromWindowStart = time - currentTime;
            auto pastMeasures = (timeFromWindowStart / measureLength).toInteger();
            return currentMeasure + pastMeasures;
        }

        auto timeWindow = nextChangeTime - currentTime;
        auto measuresInCurrentTS = (timeWindow / measureLength).toInteger();

        currentTime += measureLength * Fraction(measuresInCurrentTS, 1);
        currentMeasure += measuresInCurrentTS;

        it = itNext;
    }

    throw std::runtime_error("should never reach here.");
}

Fraction TimeTable::timeInMeasure(Fraction time) const
{
    if (time <= Fraction::zero() || timeSignatures.empty()) {
        return Fraction::zero();
    }

    auto currentTime = Fraction::zero();

    auto it = timeSignatures.begin();

    while (it != timeSignatures.end()) {
        auto measureLength = Fraction{it->second->count, it->second->unit};

        auto itNext = std::next(it);

        if (itNext == timeSignatures.end() || time < itNext->first) {
            Fraction timeFromWindowStart = time - currentTime;
            return timeFromWindowStart % measureLength;
        }

        auto nextChangeTime = itNext->first;
        auto timeWindow = nextChangeTime - currentTime;
        auto measuresInCurrentTS = (timeWindow / measureLength).toInteger();

        currentTime += measureLength * Fraction(measuresInCurrentTS, 1);

        it = itNext;
    }

    throw std::runtime_error("should never reach here.");
}

ChangeSet ChangeSet::operator|(const ChangeSet &other) const
{
    auto unionEnd = end && other.end ? std::optional(std::max(*end, *other.end)) : std::nullopt;
    return {std::min(begin, other.begin), unionEnd};
}

Document Document::newDocument()
{
    Document document;

    auto timeSignature = std::make_shared<TimeSignature>();
    timeSignature->id = ID::generate();
    timeSignature->count = 4;
    timeSignature->unit = 4;

    document.setTimeSignature(timeSignature);

    auto part = std::make_shared<Part>();
    part->id = ID::generate();

    document.addPart(part);

    auto staff = std::make_shared<Staff>();
    staff->id = ID::generate();

    document.addStaff(part, staff);

    auto clefEvent = std::make_shared<ClefEvent>();
    clefEvent->id = ID::generate();
    clefEvent->sign = ClefSign::G;
    clefEvent->staffPosition = -2;

    document.setClef(staff, clefEvent);

    // Nobody observes the document yet. This only drops the changes recorded while building it.
    document.notify();

    return document;
}

std::expected<ParsedDocument, std::string> Document::fromFile(const std::filesystem::path &filepath)
{
    return DocumentParser::parseFromFile(filepath);
}

std::expected<void, std::string> Document::save(const std::filesystem::path &filepath) const
{
    auto mnx = DocumentWriter::write(*this);
    if (!mnx) {
        return std::unexpected(mnx.error());
    }
    return mnx->save(filepath);
}

namespace {

template <typename T>
ChangeSet untilNextChange(const std::map<Fraction, T> &changes, Fraction time)
{
    auto next = changes.upper_bound(time);
    return {time, next == changes.end() ? std::nullopt : std::optional(next->first)};
}

}

void Document::setTimeSignature(std::shared_ptr<TimeSignature> timeSignature)
{
    timeTable.timeSignatures[timeSignature->time] = timeSignature;
    recordChange(untilNextChange(timeTable.timeSignatures, timeSignature->time));
}

void Document::setKeySignature(std::shared_ptr<KeySignature> keySignature)
{
    keySignatures[keySignature->time] = keySignature;
    recordChange(untilNextChange(keySignatures, keySignature->time));
}

void Document::setBarline(std::shared_ptr<Barline> barline)
{
    barlines[barline->time] = barline;
    recordChange(untilNextChange(barlines, barline->time));
}

void Document::removeTimeSignature(Fraction time)
{
    if (timeTable.timeSignatures.erase(time)) {
        recordChange(untilNextChange(timeTable.timeSignatures, time));
    }
}

void Document::removeKeySignature(Fraction time)
{
    if (keySignatures.erase(time)) {
        recordChange(untilNextChange(keySignatures, time));
    }
}

void Document::removeBarline(Fraction time)
{
    if (barlines.erase(time)) {
        recordChange(untilNextChange(barlines, time));
    }
}

void Document::setMinimumMeasureCount(int count)
{
    // The measures from the first one that is added or taken away.
    auto from = std::min(minimumMeasures, count) + 1;
    minimumMeasures = count;
    recordChange({timeTable.timeForMeasure(from), std::nullopt});
}

void Document::addPart(std::shared_ptr<Part> part)
{
    insertPart(std::move(part), parts.size());
}

void Document::insertPart(std::shared_ptr<Part> part, std::size_t index)
{
    parts.insert(parts.begin() + static_cast<std::ptrdiff_t>(index), std::move(part));
    recordChange({Fraction::zero(), std::nullopt});
}

void Document::removePart(std::shared_ptr<Part> part)
{
    std::erase(parts, part);
    recordChange({Fraction::zero(), std::nullopt});
}

void Document::movePart(std::shared_ptr<Part> part, std::size_t index)
{
    std::erase(parts, part);
    insertPart(std::move(part), index);
}

void Document::setPartName(std::shared_ptr<Part> part, std::string name, std::string shortName)
{
    part->name = std::move(name);
    part->shortName = std::move(shortName);
    recordChange({Fraction::zero(), std::nullopt});
}

void Document::addStaff(std::shared_ptr<Part> part, std::shared_ptr<Staff> staff)
{
    staff->parent = part;
    while (staff->voices.size() < VoiceCount) {
        auto voice = std::make_shared<Voice>();
        voice->id = ID::generate();
        voice->parent = staff;
        staff->voices.push_back(voice);
    }
    part->staffs.push_back(staff);
    recordChange({Fraction::zero(), std::nullopt});
}

void Document::removeStaff(std::shared_ptr<Staff> staff)
{
    std::erase(staff->parent.lock()->staffs, staff);
    recordChange({Fraction::zero(), std::nullopt});
}

void Document::setTuning(std::shared_ptr<Part> part, std::vector<Pitch> tuning)
{
    part->tuning = std::move(tuning);
    recordChange({Fraction::zero(), std::nullopt});
}

void Document::setOctaveTransposition(std::shared_ptr<Part> part, int octaves)
{
    part->octaveTransposition = octaves;
    recordChange({Fraction::zero(), std::nullopt});
}

void Document::setNotation(std::shared_ptr<Staff> staff, StaffNotation notation)
{
    staff->notation = notation;
    recordChange({Fraction::zero(), std::nullopt});
}

void Document::setClef(std::shared_ptr<Staff> staff, std::shared_ptr<ClefEvent> clefEvent)
{
    clefEvent->parent = staff;
    staff->clefEvents[clefEvent->time] = clefEvent;
    recordChange(untilNextChange(staff->clefEvents, clefEvent->time));
}

void Document::removeClef(std::shared_ptr<Staff> staff, Fraction time)
{
    if (staff->clefEvents.erase(time)) {
        recordChange(untilNextChange(staff->clefEvents, time));
    }
}

void Document::insertEvent(std::shared_ptr<Voice> voice, std::shared_ptr<VoiceEvent> event)
{
    event->parent = voice;
    if (event->is<NoteEvent>()) {
        auto noteEvent = std::static_pointer_cast<NoteEvent>(event);
        for (auto &note : noteEvent->notes) {
            note->parent = noteEvent;
        }
    }

    voice->events.insert({event->time, event});
    recordChange({event->time, event->time + event->duration});
}

void Document::removeEvent(std::shared_ptr<VoiceEvent> event)
{
    auto voice = event->parent.lock();
    if (!voice) {
        throw std::logic_error("The event is not in a voice.");
    }

    auto [begin, end] = voice->events.equal_range(event->time);
    auto it = std::find_if(begin, end, [&](const auto &pair) {
        return pair.second == event;
    });
    if (it == end) {
        throw std::logic_error("The event is not in its parent voice.");
    }

    voice->events.erase(it);
    recordChange({event->time, event->time + event->duration});
}

void Document::addNote(std::shared_ptr<NoteEvent> noteEvent, std::shared_ptr<Note> note)
{
    note->parent = noteEvent;
    noteEvent->notes.push_back(note);
    recordChange({noteEvent->time, noteEvent->time + noteEvent->duration});
}

void Document::removeNote(std::shared_ptr<Note> note)
{
    auto noteEvent = note->parent.lock();
    if (!noteEvent) {
        throw std::logic_error("The note is not in a note event.");
    }

    std::erase(noteEvent->notes, note);
    note->parent.reset();
    recordChange({noteEvent->time, noteEvent->time + noteEvent->duration});
}

void Document::setPitch(std::shared_ptr<Note> note, Pitch pitch)
{
    auto noteEvent = note->parent.lock();
    if (!noteEvent) {
        throw std::logic_error("The note is not in a note event.");
    }

    note->pitch = pitch;
    recordChange({noteEvent->time, noteEvent->time + noteEvent->duration});
}

void Document::setTab(std::shared_ptr<Note> note, std::optional<TabPosition> tab)
{
    auto noteEvent = note->parent.lock();
    if (!noteEvent) {
        throw std::logic_error("The note is not in a note event.");
    }

    note->tab = tab;
    recordChange({noteEvent->time, noteEvent->time + noteEvent->duration});
}

void Document::setDuration(std::shared_ptr<VoiceEvent> event, Fraction duration)
{
    recordChange({event->time, event->time + std::max(event->duration, duration)});
    event->duration = duration;
}

void Document::setTied(std::shared_ptr<Note> note, bool tied)
{
    auto noteEvent = note->parent.lock();
    if (!noteEvent) {
        throw std::logic_error("The note is not in a note event.");
    }

    note->tied = tied;
    // The tie ends at the next note event, which can be anywhere later.
    recordChange({noteEvent->time, std::nullopt});
}

void Document::addSlur(std::shared_ptr<Voice> voice, std::shared_ptr<Slur> slur)
{
    slur->parent = voice;
    voice->slurs.push_back(slur);
    recordSlurChange(*slur);
}

void Document::removeSlur(std::shared_ptr<Slur> slur)
{
    auto voice = slur->parent.lock();
    if (!voice || std::erase(voice->slurs, slur) == 0) {
        throw std::logic_error("The slur is not in its voice.");
    }
    recordSlurChange(*slur);
}

std::shared_ptr<TupletGroup> Voice::tupletAt(Fraction time) const
{
    auto it = tuplets.upper_bound(time);
    if (it == tuplets.begin() || std::prev(it)->second->end() <= time) {
        return nullptr;
    }
    return std::prev(it)->second;
}

std::vector<StaffRow> rowsOf(const Staff &staff)
{
    auto part = staff.parent.lock();
    if (!part || part->tuning.empty()) {
        return {StaffRow::Standard};
    }
    switch (staff.notation) {
    case StaffNotation::Standard:
        return {StaffRow::Standard};
    case StaffNotation::Tab:
        return {StaffRow::Tab};
    case StaffNotation::Both:
        return {StaffRow::Standard, StaffRow::Tab};
    }
    throw std::logic_error("Unknown StaffNotation");
}

void Document::addTuplet(std::shared_ptr<Voice> voice, std::shared_ptr<TupletGroup> tuplet)
{
    tuplet->parent = voice;
    voice->tuplets.insert({tuplet->time, tuplet});
    recordChange({tuplet->time, tuplet->end()});
}

void Document::removeTuplet(std::shared_ptr<TupletGroup> tuplet)
{
    auto voice = tuplet->parent.lock();
    if (!voice || voice->tuplets.erase(tuplet->time) == 0) {
        throw std::logic_error("The tuplet is not in its voice.");
    }
    recordChange({tuplet->time, tuplet->end()});
}

void Document::setSlurStart(std::shared_ptr<Slur> slur, ID start)
{
    recordSlurChange(*slur);
    slur->start = start;
    recordSlurChange(*slur);
}

void Document::setSlurEnd(std::shared_ptr<Slur> slur, ID end)
{
    recordSlurChange(*slur);
    slur->end = end;
    recordSlurChange(*slur);
}

// The slur covers the time from its start to the end of its last event.
// An end that is not in the voice, such as an event that an undo removed, covers the rest of the piece.
void Document::recordSlurChange(const Slur &slur)
{
    auto voice = slur.parent.lock();
    if (!voice) {
        throw std::logic_error("The slur is not in a voice.");
    }

    auto find = [&](ID id) {
        return std::ranges::find_if(voice->events, [&](auto &pair) { return pair.second->id == id; });
    };
    auto start = find(slur.start);
    auto end = find(slur.end);
    auto begin = start == voice->events.end() ? Fraction::zero() : start->first;
    if (end == voice->events.end()) {
        recordChange({begin, std::nullopt});
        return;
    }
    recordChange({begin, end->first + end->second->duration});
}

void Document::shiftEvents(std::shared_ptr<Voice> voice, Fraction from, Fraction duration)
{
    // Take all the nodes out before putting any back, so that a moved event is never visited twice.
    std::vector<decltype(voice->events)::node_type> nodes;
    auto it = voice->events.lower_bound(from);
    while (it != voice->events.end()) {
        nodes.push_back(voice->events.extract(it++));
    }

    for (auto &node : nodes) {
        node.key() += duration;
        node.mapped()->time = node.key();
        voice->events.insert(std::move(node));
    }

    std::vector<decltype(voice->tuplets)::node_type> tupletNodes;
    auto tupletIt = voice->tuplets.lower_bound(from);
    while (tupletIt != voice->tuplets.end()) {
        tupletNodes.push_back(voice->tuplets.extract(tupletIt++));
    }
    for (auto &node : tupletNodes) {
        node.key() += duration;
        node.mapped()->time = node.key();
        voice->tuplets.insert(std::move(node));
    }

    recordChange({std::min(from, from + duration), std::nullopt});
}

void Document::recordChange(const ChangeSet &change)
{
    changes = changes ? *changes | change : change;
}

void Document::addObserver(std::shared_ptr<Observer> observer)
{
    observers.push_back(observer);
}

void Document::notify()
{
    if (!changes) {
        return;
    }

    auto notifiedChanges = *changes;
    changes.reset();

    std::erase_if(observers, [&](auto &&weak) {
        if (auto observer = weak.lock()) {
            observer->update(*this, notifiedChanges);
            return false;
        }
        return true;
    });
}

int TimeTable::measuresUntil(Fraction time) const
{
    auto measureNumber = measureForTime(time);
    return Fraction::zero() < timeInMeasure(time) ? measureNumber : measureNumber - 1;
}

int Document::measureCount() const
{
    Fraction timeAtEnd;

    for (auto &part : parts) {
        for (auto &staff : part->staffs) {
            if (!staff->clefEvents.empty()) {
                timeAtEnd = std::max(timeAtEnd, staff->clefEvents.rbegin()->second->time);
            }

            for (auto &voice : staff->voices) {
                if (!voice->events.empty()) {
                    auto event = voice->events.rbegin()->second;
                    timeAtEnd = std::max(timeAtEnd, event->time + event->duration);
                }
            }
        }
    }

    return std::max(minimumMeasures, timeTable.measuresUntil(timeAtEnd));
}
