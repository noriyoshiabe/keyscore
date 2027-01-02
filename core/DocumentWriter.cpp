#include "DocumentWriter.h"

#include "Document.h"
#include "MNX.h"
#include "RhythmSpelling.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <expected>
#include <format>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

std::string toString(NoteValueBase base)
{
    switch (base) {
    case NoteValueBase::_128th: return "128th";
    case NoteValueBase::_64th: return "64th";
    case NoteValueBase::_32nd: return "32nd";
    case NoteValueBase::_16th: return "16th";
    case NoteValueBase::eighth: return "eighth";
    case NoteValueBase::quarter: return "quarter";
    case NoteValueBase::half: return "half";
    case NoteValueBase::whole: return "whole";
    case NoteValueBase::breve: return "breve";
    case NoteValueBase::longa: return "longa";
    case NoteValueBase::maxima: return "maxima";
    case NoteValueBase::duplexMaxima: return "duplexMaxima";
    }
    throw std::logic_error("Unknown NoteValueBase");
}

std::string toString(BarlineType type)
{
    switch (type) {
    case BarlineType::dashed: return "dashed";
    case BarlineType::dotted: return "dotted";
    case BarlineType::_double: return "double";
    case BarlineType::final: return "final";
    case BarlineType::heavy: return "heavy";
    case BarlineType::heavyHeavy: return "heavyHeavy";
    case BarlineType::heavyLight: return "heavyLight";
    case BarlineType::noBarline: return "noBarline";
    case BarlineType::regular: return "regular";
    case BarlineType::_short: return "short";
    case BarlineType::tick: return "tick";
    }
    throw std::logic_error("Unknown BarlineType");
}

MNX::NoteValue toMNX(const NoteValue &noteValue)
{
    return {toString(noteValue.base), 0 < noteValue.dots ? std::optional(noteValue.dots) : std::nullopt};
}

// MNX writes the sounding pitch, `octaveTransposition` octaves above the written one.
MNX::Pitch toMNX(const Pitch &pitch, int octaveTransposition)
{
    return {pitch.alter != 0 ? std::optional<int>(pitch.alter) : std::nullopt, pitch.octave + octaveTransposition, std::format("{}", pitch.step)};
}

std::string toString(StaffNotation notation)
{
    switch (notation) {
    case StaffNotation::Standard:
        return "standard";
    case StaffNotation::Tab:
        return "tab";
    case StaffNotation::Both:
        return "both";
    }
    throw std::logic_error("Unknown StaffNotation");
}

// The inner and outer quantities of the part [begin, end) of a tuplet.
// The whole tuplet counts both sides in its unit, the outer length divided by `normal`, so 6:4 stays 6:4 and does not become 3:2.
// A part cut by a barline may not hold a whole number of units, so the unit is halved until both sides do.
std::expected<std::pair<MNX::NoteValueQuantity, MNX::NoteValueQuantity>, std::string> tupletQuantities(const TupletGroup &tuplet, Fraction begin, Fraction end)
{
    auto outer = end - begin;
    auto inner = outer * Fraction(tuplet.actual, tuplet.normal);

    for (auto unit = tuplet.duration / Fraction(tuplet.normal, 1); Fraction(1, 128) <= unit; unit /= Fraction(2, 1)) {
        auto innerCount = inner / unit;
        auto outerCount = outer / unit;
        auto value = singleNoteValue(unit);
        if (value && innerCount.denominator == 1 && outerCount.denominator == 1) {
            return std::pair{MNX::NoteValueQuantity{toMNX(*value), static_cast<int>(innerCount.numerator)},
                             MNX::NoteValueQuantity{toMNX(*value), static_cast<int>(outerCount.numerator)}};
        }
    }
    return std::unexpected(std::format("A tuplet {}:{} from {} to {} cannot be written in MNX.", tuplet.actual, tuplet.normal, begin, end));
}

}

std::expected<MNX, std::string> DocumentWriter::write(const Document &document)
{
    DocumentWriter writer(document);
    writer.measureCount = document.measureCount();

    MNX mnx;
    mnx.mnx.version = 1;
    mnx.global = writer.writeGlobal();
    for (auto &part : document.parts) {
        auto mnxPart = writer.writePart(*part);
        if (!mnxPart) {
            return std::unexpected(mnxPart.error());
        }
        mnx.parts.push_back(std::move(*mnxPart));
    }
    return mnx;
}

MNX::GlobalData DocumentWriter::writeGlobal()
{
    auto &timeTable = document.timeTable;
    std::vector<MNX::MeasureGlobal> measures(measureCount);

    // A time signature, a key or a barline after the last measure has nothing to stand in.
    auto measureAt = [&](Fraction time) -> MNX::MeasureGlobal * {
        auto index = timeTable.measureForTime(time) - 1;
        return index < measureCount ? &measures[index] : nullptr;
    };

    for (auto &[time, timeSignature] : timeTable.timeSignatures) {
        if (auto measure = measureAt(time)) {
            measure->time = MNX::TimeSignature{timeSignature->count, timeSignature->unit};
        }
    }
    for (auto &[time, keySignature] : document.keySignatures) {
        if (auto measure = measureAt(time)) {
            measure->key = MNX::KeySignature{keySignature->fifths};
        }
    }
    // A barline is stored at the start of the measure that it ends, as DocumentParser reads it.
    for (auto &[time, barline] : document.barlines) {
        if (auto measure = measureAt(time)) {
            measure->barline = MNX::Barline{toString(barline->barline)};
        }
    }

    return {measures};
}

std::expected<MNX::Part, std::string> DocumentWriter::writePart(const Part &part)
{
    auto &timeTable = document.timeTable;
    MNX::Part mnxPart;
    mnxPart.measures.resize(measureCount);

    if (!part.name.empty()) {
        mnxPart.name = part.name;
    }
    if (!part.shortName.empty()) {
        mnxPart.shortName = part.shortName;
    }

    // MNX numbers the staves from 1, and leaves the number out where a part has one staff.
    auto hasStaves = 1 < part.staffs.size();
    if (hasStaves) {
        mnxPart.staves = static_cast<int>(part.staffs.size());
    }

    octaveTransposition = part.octaveTransposition;
    if (octaveTransposition != 0) {
        // The interval goes from the sounding pitch to the written one.
        mnxPart.transposition = MNX::PartTransposition{{-octaveTransposition * 12, -octaveTransposition * 7}};
    }
    if (!part.tuning.empty()) {
        MNX::StringConfig config;
        for (auto &pitch : part.tuning) {
            config.strings.push_back(toMNX(pitch, octaveTransposition));
        }
        mnxPart.measures[0].stringConfigs = {{config, std::nullopt}};
    }
    if (std::ranges::any_of(part.staffs, [](auto &staff) { return staff->notation != StaffNotation::Standard; })) {
        mnxPart.staffNotations.emplace();
        for (auto &staff : part.staffs) {
            mnxPart.staffNotations->push_back(toString(staff->notation));
        }
    }

    for (auto [staffIndex, staff] : util::enumerate(part.staffs)) {
        auto staffNumber = hasStaves ? std::optional(static_cast<int>(staffIndex) + 1) : std::nullopt;

        for (auto &[time, clefEvent] : staff->clefEvents) {
            auto measureIndex = timeTable.measureForTime(time) - 1;
            if (measureCount <= measureIndex) {
                continue;
            }
            auto &clefs = mnxPart.measures[measureIndex].clefs;
            if (!clefs) {
                clefs.emplace();
            }
            auto position = std::optional<MNX::RhythmicPosition>();
            if (auto timeInMeasure = timeTable.timeInMeasure(time); Fraction::zero() < timeInMeasure) {
                position = MNX::RhythmicPosition{{timeInMeasure.numerator, timeInMeasure.denominator}};
            }
            clefs->push_back({MNX::Clef{std::format("{}", clefEvent->sign), clefEvent->staffPosition}, position, staffNumber});
        }

        // The number of sequences of the staff written in each measure.
        std::vector<int> sequenceCounts(measureCount);

        for (auto [voiceIndex, voice] : util::enumerate(staff->voices)) {
            // The first voice is always written, as the layout draws it. See LayoutPlan.
            auto pieces = spellVoice(timeTable, *voice, measureCount, voiceIndex == 0);

            pieceTimes.clear();
            for (auto &[_, measurePieces] : pieces) {
                for (auto &piece : measurePieces) {
                    if (piece.noteEvent) {
                        pieceTimes[piece.noteEvent.get()].push_back(piece.time);
                    }
                }
            }

            for (int measureIndex = 0; measureIndex < measureCount; ++measureIndex) {
                auto measureNumber = measureIndex + 1;
                auto &measurePieces = pieces[measureNumber];
                if (measurePieces.empty()) {
                    continue;
                }

                // MNX gives no voice numbers here, and DocumentParser puts the sequences of a staff into its voices in order.
                // So the voices before this one are written as empty sequences.
                auto &sequences = mnxPart.measures[measureIndex].sequences;
                for (; sequenceCounts[measureIndex] < voiceIndex; ++sequenceCounts[measureIndex]) {
                    sequences.push_back({{}, std::nullopt, staffNumber});
                }
                auto sequence = writeSequence(*voice, measurePieces, timeTable.timeForMeasure(measureNumber), timeTable.timeForMeasure(measureNumber + 1));
                if (!sequence) {
                    return std::unexpected(sequence.error());
                }
                sequence->staff = staffNumber;
                sequences.push_back(std::move(*sequence));
                ++sequenceCounts[measureIndex];
            }
        }
    }

    return mnxPart;
}

std::expected<MNX::Sequence, std::string> DocumentWriter::writeSequence(const Voice &voice, const std::vector<SpelledPiece> &pieces, Fraction measureStart, Fraction measureEnd)
{
    MNX::Sequence sequence;

    // A rest that fills an empty measure is a whole rest whatever the time signature, which a rest event cannot say.
    if (pieces.size() == 1 && !pieces[0].noteEvent && pieces[0].time == measureStart && pieces[0].time + pieces[0].duration.time == measureEnd) {
        sequence.fullMeasure = MNX::FullMeasureRest{};
        return sequence;
    }

    for (auto it = pieces.begin(); it != pieces.end();) {
        auto tuplet = voice.tupletAt(it->time);
        if (!tuplet) {
            sequence.content.push_back(writeEvent(voice, *it));
            ++it;
            continue;
        }

        // MNX keeps a tuplet in one measure, so a tuplet across a barline is written as one tuplet in each measure.
        auto begin = std::max(tuplet->time, measureStart);
        auto end = std::min(tuplet->end(), measureEnd);
        auto quantities = tupletQuantities(*tuplet, begin, end);
        if (!quantities) {
            return std::unexpected(quantities.error());
        }

        MNX::Tuplet mnxTuplet{quantities->first, quantities->second, {}};
        for (; it != pieces.end() && it->time < end; ++it) {
            mnxTuplet.content.push_back(writeEvent(voice, *it));
        }
        sequence.content.push_back(std::move(mnxTuplet));
    }

    return sequence;
}

MNX::Event DocumentWriter::writeEvent(const Voice &voice, const SpelledPiece &piece)
{
    MNX::Event event;
    event.duration = toMNX(piece.duration);

    if (!piece.noteEvent) {
        event.rest = MNX::Rest{};
        return event;
    }

    auto &noteEvent = *piece.noteEvent;
    auto &times = pieceTimes.at(&noteEvent);
    auto next = std::ranges::upper_bound(times, piece.time);
    auto isLast = next == times.end();

    if (auto it = eventIDs.find({&noteEvent, piece.time}); it != eventIDs.end()) {
        event.id = it->second;
    }

    // A slur starts on the first piece of its event and ends on the last piece of the other.
    if (piece.time == noteEvent.time) {
        for (auto &slur : voice.slurs) {
            if (slur->start != noteEvent.id) {
                continue;
            }
            auto endEvent = std::ranges::find_if(voice.events, [&](auto &entry) { return entry.second->id == slur->end; });
            // A slur whose end is not in the voice is not drawn, and not written.
            if (endEvent == voice.events.end() || !endEvent->second->is<NoteEvent>()) {
                continue;
            }
            auto &end = endEvent->second->as<NoteEvent>();
            if (!event.slurs) {
                event.slurs.emplace();
            }
            event.slurs->push_back({eventID(end, pieceTimes.at(&end).back())});
        }
    }

    // The note event right after this one, for the ties that the document stores.
    // A tie to a later event, after a rest that fills a gap, is not drawn, and is not written.
    const NoteEvent *nextEvent = nullptr;
    if (auto it = voice.events.upper_bound(noteEvent.time);
        isLast && it != voice.events.end() && it->first == noteEvent.time + noteEvent.duration && it->second->is<NoteEvent>()) {
        nextEvent = &it->second->as<NoteEvent>();
    }

    event.notes.emplace();
    for (auto &note : noteEvent.notes) {
        MNX::Note mnxNote;
        mnxNote.pitch = toMNX(note->pitch, octaveTransposition);
        if (note->tab) {
            mnxNote.tab = MNX::NoteTab{note->tab->string, note->tab->fret};
        }
        if (auto it = noteIDs.find({note.get(), piece.time}); it != noteIDs.end()) {
            mnxNote.id = it->second;
        }

        std::optional<std::string> target;
        if (!isLast) {
            target = noteID(*note, *next);
        }
        else if (note->tied && nextEvent) {
            auto end = std::ranges::find_if(nextEvent->notes, [&](auto &other) { return other->pitch == note->pitch; });
            if (end != nextEvent->notes.end()) {
                target = noteID(**end, nextEvent->time);
            }
        }
        if (target) {
            mnxNote.ties = std::vector{MNX::Tie{target}};
        }

        event.notes->push_back(std::move(mnxNote));
    }

    return event;
}

std::string DocumentWriter::eventID(const NoteEvent &noteEvent, Fraction pieceTime)
{
    auto [it, inserted] = eventIDs.try_emplace({&noteEvent, pieceTime});
    if (inserted) {
        it->second = std::format("e{}", eventIDs.size());
    }
    return it->second;
}

std::string DocumentWriter::noteID(const Note &note, Fraction pieceTime)
{
    auto [it, inserted] = noteIDs.try_emplace({&note, pieceTime});
    if (inserted) {
        it->second = std::format("n{}", noteIDs.size());
    }
    return it->second;
}
