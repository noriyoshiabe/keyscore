#include "DocumentParser.h"

#include "Document.h"
#include "MNX.h"
#include "ParseWarning.h"
#include "PitchSpelling.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <format>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace {

auto between = [](auto val, auto low, auto high) {
    return low <= val && val <= high;
};

auto includes = [](const auto &container, const auto &value) {
    return std::ranges::any_of(container, [value](const auto &x) { return x == value; });
};

// MNX writes the sounding pitch, and the document keeps the written one, `octaveTransposition` octaves above it.
std::expected<Pitch, std::string> parsePitch(const MNX::Pitch &mnxPitch, int octaveTransposition)
{
    static const std::unordered_map<std::string_view, NoteStep> steps = {
        {"A", NoteStep::A},
        {"B", NoteStep::B},
        {"C", NoteStep::C},
        {"D", NoteStep::D},
        {"E", NoteStep::E},
        {"F", NoteStep::F},
        {"G", NoteStep::G},
    };

    Pitch pitch{};

    if (mnxPitch.alter) {
        auto alter = mnxPitch.alter.value();
        if (!between(alter, -3, 3)) {
            return std::unexpected(std::format("alter of Pitch is invalid.: {}", alter));
        }
        pitch.alter = alter;
    }

    auto octave = mnxPitch.octave;
    if (!between(octave, -1, 9)) {
        return std::unexpected(std::format("octave of Pitch is invalid.: {}", octave));
    }
    pitch.octave = octave - octaveTransposition;

    auto step = steps.find(mnxPitch.step);
    if (step == steps.end()) {
        return std::unexpected(std::format("Unknown NoteStep: {}", mnxPitch.step));
    }
    pitch.step = step->second;

    return pitch;
}

// The octaves that a part sounds above its written pitch, or none for a transposition that is not by octaves.
// Keyscore has one key for the whole piece, so it cannot write a part in another key.
// See docs/decisions/0052-octave-transpositions.md.
std::optional<int> octaveTransposition(const MNX::PartTransposition &mnxTransposition)
{
    auto [halfSteps, staffDistance] = mnxTransposition.interval;
    if (halfSteps % 12 != 0 || staffDistance != halfSteps / 12 * 7) {
        return std::nullopt;
    }
    // The interval goes from the sounding pitch to the written one, so a guitar, written an octave above, has 12.
    return -halfSteps / 12;
}

// MNX lets a tab leave out the fret, which then follows from the pitch and the string.
// A tab that the tuning cannot play is dropped, as if no string could play the note.
std::optional<TabPosition> tabPosition(const MNX::NoteTab &mnxTab, const Pitch &pitch, const std::vector<Pitch> &tuning)
{
    if (!between(mnxTab.string, 1, static_cast<int>(tuning.size()))) {
        return std::nullopt;
    }
    auto fret = mnxTab.fret.value_or(semitones(pitch) - semitones(tuning[mnxTab.string - 1]));
    if (!between(fret, 0, MaxFret)) {
        return std::nullopt;
    }
    return TabPosition{mnxTab.string, fret};
}

std::expected<StaffNotation, std::string> parseStaffNotation(std::string_view str)
{
    static const std::unordered_map<std::string_view, StaffNotation> conversion = {
        {"standard", StaffNotation::Standard},
        {"tab", StaffNotation::Tab},
        {"both", StaffNotation::Both},
    };

    auto it = conversion.find(str);
    if (it == conversion.end()) {
        return std::unexpected(std::format("Unknown staff notation: {}", str));
    }
    return it->second;
}

std::expected<NoteValueBase, std::string> convertNoteValueBase(std::string_view str)
{
    static const std::unordered_set<std::string_view> unsupported = {
        "4096th",
        "2048th",
        "1024th",
        "512th",
        "256th",
    };

    if (unsupported.contains(str)) {
        return std::unexpected(std::format("Unsupported NoteValueBase: {}", str));
    }

    static const std::unordered_map<std::string_view, NoteValueBase> conversion = {
        {"128th", NoteValueBase::_128th},
        {"64th", NoteValueBase::_64th},
        {"32nd", NoteValueBase::_32nd},
        {"16th", NoteValueBase::_16th},
        {"eighth", NoteValueBase::eighth},
        {"quarter", NoteValueBase::quarter},
        {"half", NoteValueBase::half},
        {"whole", NoteValueBase::whole},
        {"breve", NoteValueBase::breve},
        {"longa", NoteValueBase::longa},
        {"maxima", NoteValueBase::maxima},
        {"duplexMaxima", NoteValueBase::duplexMaxima},
    };

    auto it = conversion.find(str);
    if (it == conversion.end()) {
        return std::unexpected(std::format("Unknown NoteValueBase: {}", str));
    }

    return it->second;
}

std::expected<Fraction, std::string> noteValueBaseToFraction(NoteValueBase noteValueBase)
{
    static const std::unordered_map<NoteValueBase, Fraction> conversion = {
        {NoteValueBase::_128th, Fraction{1, 128}},
        {NoteValueBase::_64th, Fraction{1, 64}},
        {NoteValueBase::_32nd, Fraction{1, 32}},
        {NoteValueBase::_16th, Fraction{1, 16}},
        {NoteValueBase::eighth, Fraction{1, 8}},
        {NoteValueBase::quarter, Fraction{1, 4}},
        {NoteValueBase::half, Fraction{1, 2}},
        {NoteValueBase::whole, Fraction{1, 1}},
        {NoteValueBase::breve, Fraction{2, 1}},
        {NoteValueBase::longa, Fraction{4, 1}},
        {NoteValueBase::maxima, Fraction{8, 1}},
        {NoteValueBase::duplexMaxima, Fraction{16, 1}},
    };

    auto it = conversion.find(noteValueBase);
    if (it == conversion.end()) {
        return std::unexpected(std::format("Unexpected NoteValueBase enum: {}", static_cast<int>(noteValueBase)));
    }

    return it->second;
}

Fraction applyDots(Fraction baseNote, int dots)
{
    if (dots <= 0) {
        return baseNote;
    }

    int64_t denominator = static_cast<int64_t>(1) << dots;
    int64_t numerator = (denominator << 1) - 1;
    Fraction dotMultiplier{numerator, denominator};

    return baseNote * dotMultiplier;
}

std::expected<NoteValue, std::string> parseNoteValue(const MNX::NoteValue &mnxNoteValue)
{
    auto base = convertNoteValueBase(mnxNoteValue.base);
    if (!base) {
        return std::unexpected(base.error());
    }
    auto time = noteValueBaseToFraction(base.value());
    if (!time) {
        return std::unexpected(time.error());
    }

    int dots = mnxNoteValue.dots.value_or(0);
    if (!between(dots, 0, 5)) {
        return std::unexpected(std::format("dots of NoteValue is invalid.: {}", dots));
    }

    return NoteValue{applyDots(time.value(), dots), base.value(), dots};
}

std::expected<Fraction, std::string> parseFraction(const std::array<int64_t, 2> &mnxFraction)
{
    if (mnxFraction[1] == 0) {
        return std::unexpected(std::format("denominator of fraction is zero.: {}/{}", mnxFraction[0], mnxFraction[1]));
    }

    return Fraction(mnxFraction[0], mnxFraction[1]);
}

std::expected<Fraction, std::string> parseNoteValueQuantity(const MNX::NoteValueQuantity &mnxQuantity)
{
    auto duration = parseNoteValue(mnxQuantity.duration);
    if (!duration) {
        return std::unexpected(duration.error());
    }

    return duration->time * Fraction(mnxQuantity.multiple, 1);
}

}

std::expected<ParsedDocument, std::string> DocumentParser::parseFromFile(const std::filesystem::path &filepath)
{
    auto mnx = MNX::load(filepath);
    if (!mnx) {
        return std::unexpected(mnx.error());
    }
    util::debugln(util::debug_category::mnx, "{}", mnx->dump());

    auto document = DocumentParser(mnx.value()).parse();
    if (!document) {
        return std::unexpected(document.error());
    }

    return document;
}

ParseWarning DocumentParser::warningHere(ParseWarningKind kind) const
{
    return {kind, currentPartNumber, currentMeasure};
}

void DocumentParser::warn(ParseWarningKind kind)
{
    warnings.push_back(warningHere(kind));
}

std::string DocumentParser::placed(const std::string &message, bool inMeasure) const
{
    auto place = parseWarningPlace({ParseWarningKind::UnknownContent, currentPartNumber, inMeasure ? currentMeasure : 0});
    return std::format("In {}: {}", place, message);
}

std::expected<ParsedDocument, std::string> DocumentParser::parse()
{
    if (auto result = parseGlobal(); !result) {
        return std::unexpected(result.error());
    }
    if (auto result = parseParts(); !result) {
        return std::unexpected(result.error());
    }
    connectTiesAndSlurs();
    for (auto &part : document.parts) {
        for (auto &staff : part->staffs) {
            for (auto &voice : staff->voices) {
                joinTieChains(voice);
            }
        }
    }

    // Nobody observes the document yet. This only drops the changes recorded while building it.
    document.notify();

    return ParsedDocument{std::move(document), std::move(warnings)};
}

std::expected<void, std::string> DocumentParser::parseGlobal()
{
    currentMeasure = 1;
    document.setMinimumMeasureCount(std::max(1, static_cast<int>(mnx.global.measures.size())));

    for (auto mnxMeasureGlobal : mnx.global.measures) {
        auto result = parseMeasureGlobal(mnxMeasureGlobal);
        if (!result) {
            return std::unexpected(placed(result.error()));
        }

        ++currentMeasure;
    }

    return {};
}

std::expected<void, std::string> DocumentParser::parseMeasureGlobal(const MNX::MeasureGlobal &mnxMeasureGlobal)
{
    auto convertBarLineType = [](std::string_view str) -> std::expected<BarlineType, std::string> {
        static const std::unordered_map<std::string_view, BarlineType> conversion = {
            {"dashed", BarlineType::dashed},
            {"dotted", BarlineType::dotted},
            {"double", BarlineType::_double},
            {"final", BarlineType::final},
            {"heavy", BarlineType::heavy},
            {"heavyHeavy", BarlineType::heavyHeavy},
            {"heavyLight", BarlineType::heavyLight},
            {"noBarline", BarlineType::noBarline},
            {"regular", BarlineType::regular},
            {"short", BarlineType::_short},
            {"tick", BarlineType::tick},
        };

        auto it = conversion.find(str);
        if (it == conversion.end()) {
            return std::unexpected(std::format("Unknown BarlineType: {}", str));
        }

        return it->second;
    };

    auto time = document.timeTable.timeForMeasure(currentMeasure);

    if (mnxMeasureGlobal.barline) {
        auto barlineType = convertBarLineType(mnxMeasureGlobal.barline.value().type);
        if (!barlineType) {
            warn(ParseWarningKind::UnknownBarline);
        }
        document.setBarline(std::make_shared<Barline>(ID::generate(), time, barlineType.value_or(BarlineType::regular)));
    }

    if (mnxMeasureGlobal.key) {
        auto fifths = mnxMeasureGlobal.key.value().fifths;

        if (!between(fifths, -7, 7)) {
            return std::unexpected(std::format("fifths of key signature is invalid.: {}", fifths));
        }

        document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), time, fifths));
    }

    if (mnxMeasureGlobal.time) {
        auto count = mnxMeasureGlobal.time.value().count;
        auto unit = mnxMeasureGlobal.time.value().unit;

        if (!between(count, 1, 255)) {
            return std::unexpected(std::format("count of time signature is invalid.: {}", count));
        }

        static const int validUnits[] = {1, 2, 4, 8, 16, 32, 64, 128};
        if (!includes(validUnits, unit)) {
            return std::unexpected(std::format("unit of time signature is invalid.: {}", count));
        }

        document.setTimeSignature(std::make_shared<TimeSignature>(ID::generate(), time, count, unit));
    }

    return {};
}

std::expected<void, std::string> DocumentParser::parseParts()
{
    for (auto mnxPart : mnx.parts) {
        ++currentPartNumber;
        auto result = parsePart(mnxPart);
        if (!result) {
            return std::unexpected(result.error());
        }
    }

    return {};
}

std::expected<void, std::string> DocumentParser::parsePart(const MNX::Part &mnxPart)
{
    auto part = std::make_shared<Part>();

    part->id = ID::generate();

    document.addPart(part);
    document.setPartName(part, mnxPart.name.value_or(""), mnxPart.shortName.value_or(""));

    auto staves = mnxPart.staves.value_or(1);
    if (!between(staves, 1, 16)) {
        return std::unexpected(placed(std::format("staves of Part is invalid.: {}", staves), false));
    }
    for (int i = 0; i < staves; ++i) {
        auto staff = std::make_shared<Staff>();
        staff->id = ID::generate();
        document.addStaff(part, staff);
    }

    currentPart = part;
    currentMeasure = 0;

    if (mnxPart.transposition) {
        auto octaves = octaveTransposition(*mnxPart.transposition);
        if (!octaves) {
            warn(ParseWarningKind::OtherTransposition);
        }
        document.setOctaveTransposition(part, octaves.value_or(0));
    }

    currentMeasure = 1;

    for (auto mnxPartMeasure : mnxPart.measures) {
        auto result = parsePartMeasure(mnxPartMeasure);
        if (!result) {
            return std::unexpected(placed(result.error()));
        }

        ++currentMeasure;
    }

    // A tab staff needs a tuning. See docs/decisions/0049-tab-as-staff-notation.md.
    currentMeasure = 0;
    if (mnxPart.staffNotations && !part->tuning.empty()) {
        for (auto [staff, name] : std::views::zip(part->staffs, *mnxPart.staffNotations)) {
            auto notation = parseStaffNotation(name);
            if (!notation) {
                warn(ParseWarningKind::UnknownStaffNotation);
            }
            document.setNotation(staff, notation.value_or(StaffNotation::Standard));
        }
    }

    return {};
}

std::expected<void, std::string> DocumentParser::parsePartMeasure(const MNX::PartMeasure &mnxPartMeasure)
{
    // Keyscore keeps one tuning for the whole part, so it reads only the one at the start of the piece.
    // The tuning comes before the sequences, whose tabs need it.
    auto atStartOfPiece = [&](auto &config) {
        return currentMeasure == 1 && (!config.position || config.position->fraction[0] == 0);
    };
    if (mnxPartMeasure.stringConfigs && !std::ranges::all_of(*mnxPartMeasure.stringConfigs, atStartOfPiece)) {
        warn(ParseWarningKind::LaterStringConfigs);
    }
    if (currentMeasure == 1 && mnxPartMeasure.stringConfigs) {
        auto atStart = std::ranges::find_if(*mnxPartMeasure.stringConfigs, atStartOfPiece);
        if (atStart != mnxPartMeasure.stringConfigs->end()) {
            std::vector<Pitch> tuning;
            for (auto &mnxPitch : atStart->config.strings) {
                auto pitch = parsePitch(mnxPitch, currentPart->octaveTransposition);
                if (!pitch) {
                    return std::unexpected(pitch.error());
                }
                tuning.push_back(pitch.value());
            }
            document.setTuning(currentPart, std::move(tuning));
        }
    }

    if (mnxPartMeasure.clefs) {
        for (auto mnxPositionedClef : mnxPartMeasure.clefs.value()) {
            if (auto result = selectStaff(mnxPositionedClef.staff); !result) {
                return std::unexpected(result.error());
            }
            auto result = parsePositionedClef(mnxPositionedClef);
            if (!result) {
                return std::unexpected(result.error());
            }
        }
    }

    // The sequences of each staff go to its voices in order.
    std::unordered_map<int, size_t> sequenceCounts;
    for (auto &mnxSequence : mnxPartMeasure.sequences) {
        if (auto result = selectStaff(mnxSequence.staff); !result) {
            return std::unexpected(result.error());
        }
        auto result = parseSequence(mnxSequence, sequenceCounts[mnxSequence.staff.value_or(1)]++);
        if (!result) {
            return std::unexpected(result.error());
        }
    }

    return {};
}

std::expected<void, std::string> DocumentParser::selectStaff(std::optional<int> number)
{
    auto index = number.value_or(1) - 1;
    if (!between(index, 0, static_cast<int>(currentPart->staffs.size()) - 1)) {
        return std::unexpected(std::format("staff is not in the part.: {}", index + 1));
    }
    currentStaff = currentPart->staffs[index];
    return {};
}

std::expected<void, std::string> DocumentParser::parsePositionedClef(const MNX::PositionedClef &mnxPositionedClef)
{
    auto convertClefSign = [](std::string_view str) -> std::expected<ClefSign, std::string> {
        static const std::unordered_map<std::string_view, ClefSign> conversion = {
            {"C", ClefSign::C},
            {"F", ClefSign::F},
            {"G", ClefSign::G},
            {"P", ClefSign::P},
        };

        auto it = conversion.find(str);
        if (it == conversion.end()) {
            return std::unexpected(std::format("Unknown ClefSign: {}", str));
        }

        return it->second;
    };

    auto clef = ClefEvent{};
    clef.id = ID::generate();

    auto clefSign = convertClefSign(mnxPositionedClef.clef.sign);
    if (!clefSign) {
        warn(ParseWarningKind::UnknownClef);
        return {};
    }
    clef.sign = clefSign.value();

    auto staffPosition = mnxPositionedClef.clef.staffPosition;
    if (!between(staffPosition, -128, 127)) {
        return std::unexpected(std::format("staffPosition of Clef is invalid.: {}", staffPosition));
    }
    clef.staffPosition = staffPosition;

    auto time = document.timeTable.timeForMeasure(currentMeasure);
    if (mnxPositionedClef.position) {
        auto position = parseFraction(mnxPositionedClef.position->fraction);
        if (!position) {
            return std::unexpected(position.error());
        }
        time += position.value();
    }

    clef.time = time;

    document.setClef(currentStaff, std::make_shared<ClefEvent>(clef));

    return {};
}

std::expected<void, std::string> DocumentParser::parseSequence(const MNX::Sequence &mnxSequence, size_t voiceIndex)
{
    // TODO: Match the sequences of different measures by their MNX `voice` property, when they have one.
    if (currentStaff->voices.size() <= voiceIndex) {
        warn(ParseWarningKind::ExtraVoices);
        return {};
    }

    currentVoice = currentStaff->voices[voiceIndex];
    currentTimeOnMeasure = Fraction{};

    for (auto mnxSequenceContent : mnxSequence.content) {
        // TODO: Draw a placeholder for grace notes and tremolos. See docs/decisions/0003-error-handling.md.
        // Until then they are skipped, and the time they take stays empty.
        auto result = std::visit(util::overloaded{
                                     [&](const MNX::Event &mnxEvent) { return parseEvent(mnxEvent); },
                                     // Grace notes take no time in the measure.
                                     [&](const MNX::Grace &) {
                                         warn(ParseWarningKind::GraceNotes);
                                         return std::expected<void, std::string>{};
                                     },
                                     [&](const MNX::Tuplet &mnxTuplet) { return parseTuplet(mnxTuplet); },
                                     [&](const MNX::MultiNoteTremolo &mnxTremolo) {
                                         warn(ParseWarningKind::Tremolos);
                                         return skip(parseNoteValueQuantity(mnxTremolo.outer));
                                     },
                                     [&](const MNX::Space &mnxSpace) {
                                         warn(ParseWarningKind::Spaces);
                                         return skip(parseFraction(mnxSpace.duration));
                                     },
                                     // Its time is not known, so the events after it come earlier than they should.
                                     [&](const MNX::UnknownContent &) {
                                         warn(ParseWarningKind::UnknownContent);
                                         return std::expected<void, std::string>{};
                                     },
                                 },
                                 mnxSequenceContent);
        if (!result) {
            return std::unexpected(result.error());
        }
    }

    return {};
}

std::expected<void, std::string> DocumentParser::skip(const std::expected<Fraction, std::string> &duration)
{
    if (!duration) {
        return std::unexpected(duration.error());
    }

    currentTimeOnMeasure += duration.value();

    return {};
}

std::expected<void, std::string> DocumentParser::parseEvent(const MNX::Event &mnxEvent, Fraction scale)
{
    currentTime = currentTimeOnMeasure + document.timeTable.timeForMeasure(currentMeasure);

    auto duration = parseNoteValue(mnxEvent.duration);
    if (!duration) {
        return std::unexpected(duration.error());
    }

    if (mnxEvent.kitNotes) {
        warn(ParseWarningKind::KitNotes);
    }
    // Rests are not stored. Their time stays empty, and the layout draws rests there.
    // See docs/decisions/0036-implicit-rests.md.
    if (!mnxEvent.notes || mnxEvent.notes->empty()) {
        currentTimeOnMeasure += duration->time * scale;
        return {};
    }

    auto noteEvent = std::make_shared<NoteEvent>();

    noteEvent->id = ID::generate();
    noteEvent->time = currentTime;
    noteEvent->duration = duration->time * scale;

    currentNoteEvent = noteEvent;

    if (mnxEvent.id) {
        noteEventsByID[*mnxEvent.id] = noteEvent;
    }
    if (mnxEvent.slurs) {
        for (auto &mnxSlur : *mnxEvent.slurs) {
            pendingSlurs.push_back({noteEvent, mnxSlur.target, warningHere(ParseWarningKind::SkippedSlurs)});
        }
    }

    if (mnxEvent.notes) {
        for (auto mnxNote : mnxEvent.notes.value()) {
            auto result = parseNote(mnxNote);
            if (!result) {
                return std::unexpected(result.error());
            }
        }
    }

    currentTimeOnMeasure += noteEvent->duration;

    document.insertEvent(currentVoice, noteEvent);

    return {};
}

std::expected<void, std::string> DocumentParser::parseNote(const MNX::Note &mnxNote)
{
    auto note = std::make_shared<Note>();

    note->id = ID::generate();

    auto pitch = parsePitch(mnxNote.pitch, currentPart->octaveTransposition);
    if (!pitch) {
        return std::unexpected(pitch.error());
    }
    note->pitch = pitch.value();

    if (mnxNote.tab) {
        note->tab = tabPosition(*mnxNote.tab, note->pitch, currentPart->tuning);
    }

    if (mnxNote.id) {
        notesByID[*mnxNote.id] = note;
    }
    if (mnxNote.ties) {
        for (auto &mnxTie : *mnxNote.ties) {
            // A tie without a target lets the note ring, which Keyscore cannot store.
            if (mnxTie.target) {
                pendingTies.push_back({note, *mnxTie.target, warningHere(ParseWarningKind::SkippedTies)});
            }
            else {
                warn(ParseWarningKind::SkippedTies);
            }
        }
    }

    currentNoteEvent->notes.push_back(std::move(note));

    return {};
}

void DocumentParser::joinTieChains(const std::shared_ptr<Voice> &voice)
{
    // The note of `next` that each note of `event` is tied to, when every note is tied to one and `next` has no other notes.
    auto tieTargets = [](const NoteEvent &event, const NoteEvent &next) {
        std::vector<std::shared_ptr<Note>> targets;
        if (event.notes.size() != next.notes.size()) {
            return targets;
        }
        for (auto &note : event.notes) {
            auto target = std::ranges::find_if(next.notes, [&](auto &other) { return other->pitch == note->pitch; });
            if (!note->tied || target == next.notes.end()) {
                return std::vector<std::shared_ptr<Note>>{};
            }
            targets.push_back(*target);
        }
        return targets;
    };

    for (auto it = voice->events.begin(); it != voice->events.end();) {
        auto next = std::next(it);
        if (next == voice->events.end()) {
            break;
        }
        auto event = std::static_pointer_cast<NoteEvent>(it->second);
        auto nextEvent = std::static_pointer_cast<NoteEvent>(next->second);
        auto targets = tieTargets(*event, *nextEvent);
        // A note cannot be one event in and out of a tuplet, or in two of them.
        auto joinable = !targets.empty() && nextEvent->time == event->time + event->duration && voice->tupletAt(event->time) == voice->tupletAt(nextEvent->time);
        if (!joinable) {
            ++it;
            continue;
        }

        for (auto [note, target] : std::views::zip(event->notes, targets)) {
            document.setTied(note, target->tied);
        }
        for (auto &slur : std::vector(voice->slurs)) {
            if (slur->start == nextEvent->id) {
                document.setSlurStart(slur, event->id);
            }
            if (slur->end == nextEvent->id) {
                document.setSlurEnd(slur, event->id);
            }
            if (slur->start == slur->end) {
                document.removeSlur(slur);
            }
        }
        document.removeEvent(nextEvent);
        document.setDuration(event, event->duration + nextEvent->duration);
    }
}

void DocumentParser::connectTiesAndSlurs()
{
    for (auto &[note, target, skipped] : pendingTies) {
        auto it = notesByID.find(target);
        if (it == notesByID.end()) {
            warnings.push_back(skipped);
            continue;
        }
        auto &end = it->second;
        auto start = note->parent.lock();
        auto voice = start ? start->parent.lock() : nullptr;
        if (!voice || note->pitch != end->pitch) {
            warnings.push_back(skipped);
            continue;
        }
        // A tie to another voice, or past the next event, as in an arpeggio, cannot be stored.
        auto next = voice->events.upper_bound(start->time);
        if (next == voice->events.end() || next->second != end->parent.lock()) {
            warnings.push_back(skipped);
            continue;
        }
        document.setTied(note, true);
    }

    for (auto &[start, target, skipped] : pendingSlurs) {
        auto it = noteEventsByID.find(target);
        if (it == noteEventsByID.end()) {
            warnings.push_back(skipped);
            continue;
        }
        auto &end = it->second;
        auto voice = start->parent.lock();
        // Slurs to other voices cannot be stored.
        if (!voice || voice != end->parent.lock() || end->time <= start->time) {
            warnings.push_back(skipped);
            continue;
        }
        // MNX can have one slur for each note of a chord, which Keyscore draws as one.
        if (std::ranges::any_of(voice->slurs, [&](auto &slur) { return slur->start == start->id && slur->end == end->id; })) {
            continue;
        }
        document.addSlur(voice, std::make_shared<Slur>(ID::generate(), start->id, end->id));
    }
}

std::expected<void, std::string> DocumentParser::parseTuplet(const MNX::Tuplet &mnxTuplet)
{
    auto inner = parseNoteValueQuantity(mnxTuplet.inner);
    if (!inner) {
        return std::unexpected(inner.error());
    }
    auto outer = parseNoteValueQuantity(mnxTuplet.outer);
    if (!outer) {
        return std::unexpected(outer.error());
    }
    if (*inner <= Fraction::zero() || *outer <= Fraction::zero()) {
        return std::unexpected("A tuplet has no duration.");
    }

    auto tuplet = std::make_shared<TupletGroup>();
    tuplet->id = ID::generate();
    tuplet->time = currentTimeOnMeasure + document.timeTable.timeForMeasure(currentMeasure);
    tuplet->duration = *outer;

    // The number to show counts both sides in the shorter of their note values, so 3 eighths in 1 quarter is 3:2.
    // Otherwise the ratio in lowest terms.
    auto innerUnit = *inner / Fraction(mnxTuplet.inner.multiple, 1);
    auto outerUnit = *outer / Fraction(mnxTuplet.outer.multiple, 1);
    auto unit = std::min(innerUnit, outerUnit);
    auto actual = *inner / unit;
    auto normal = *outer / unit;
    if (actual.denominator != 1 || normal.denominator != 1) {
        auto ratio = *inner / *outer;
        actual = Fraction(ratio.numerator, 1);
        normal = Fraction(ratio.denominator, 1);
    }
    tuplet->actual = static_cast<int>(actual.numerator);
    tuplet->normal = static_cast<int>(normal.numerator);

    auto start = currentTimeOnMeasure;
    for (auto &mnxEvent : mnxTuplet.content) {
        auto result = parseEvent(mnxEvent, *outer / *inner);
        if (!result) {
            return std::unexpected(result.error());
        }
    }
    // The tuplet takes its outer time, whatever its events add up to.
    currentTimeOnMeasure = start + *outer;

    document.addTuplet(currentVoice, tuplet);
    return {};
}
