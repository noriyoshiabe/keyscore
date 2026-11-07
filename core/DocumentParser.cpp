#include "DocumentParser.h"

#include "Document.h"
#include "MNX.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>

namespace {

auto between = [](auto val, auto low, auto high) {
    return low <= val && val <= high;
};

auto includes = [](const auto &container, const auto &value) {
    return std::ranges::any_of(container, [value](const auto &x) { return x == value; });
};

}

std::expected<Document, std::string> DocumentParser::parseFromFile(const std::string &filepath, const std::string &schemaPath)
{
    auto mnx = MNX::load(filepath, schemaPath);
    if (!mnx) {
        return std::unexpected(mnx.error());
    }
    util::debugln("{}", mnx->dump());

    auto document = DocumentParser(mnx.value()).parse();
    if (!document) {
        return std::unexpected(document.error());
    }

    return document;
}

std::expected<Document, std::string> DocumentParser::parse()
{
    if (auto result = parseGlobal(); !result) {
        return std::unexpected(result.error());
    }
    if (auto result = parseParts(); !result) {
        return std::unexpected(result.error());
    }

    // Nobody observes the document yet. This only drops the changes recorded while building it.
    document.notify();

    return std::move(document);
}

std::expected<void, std::string> DocumentParser::parseGlobal()
{
    currentMeasure = 1;

    for (auto mnxMeasureGlobal : mnx.global.measures) {
        auto result = parseMeasureGlobal(mnxMeasureGlobal);
        if (!result) {
            return std::unexpected(result.error());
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
            return std::unexpected(barlineType.error());
        }
        document.setBarline(std::make_shared<Barline>(ID::generate(), time, barlineType.value()));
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

    // TODO: Read the number of staves and the staff of each clef and sequence from MNX.
    auto staff = std::make_shared<Staff>();

    staff->id = ID::generate();

    document.addStaff(part, staff);

    currentStaff = staff;
    currentMeasure = 1;

    for (auto mnxPartMeasure : mnxPart.measures) {
        auto result = parsePartMeasure(mnxPartMeasure);
        if (!result) {
            return std::unexpected(result.error());
        }

        ++currentMeasure;
    }

    return {};
}

std::expected<void, std::string> DocumentParser::parsePartMeasure(const MNX::PartMeasure &mnxPartMeasure)
{
    if (mnxPartMeasure.clefs) {
        for (auto mnxPositionedClef : mnxPartMeasure.clefs.value()) {
            auto result = parsePositionedClef(mnxPositionedClef);
            if (!result) {
                return std::unexpected(result.error());
            }
        }
    }

    for (auto [sequenceIndex, mnxSequence] : util::enumerate(mnxPartMeasure.sequences)) {
        auto result = parseSequence(mnxSequence, sequenceIndex);
        if (!result) {
            return std::unexpected(result.error());
        }
    }

    return {};
}

std::expected<void, std::string> DocumentParser::parsePositionedClef(const MNX::PositionedClef &mnxPositionedClef)
{
    auto convertClefSign = [](std::string_view str) -> std::expected<ClefSign, std::string> {
        static const std::unordered_map<std::string_view, ClefSign> conversion = {
            {"C", ClefSign::C},
            {"F", ClefSign::F},
            {"G", ClefSign::G},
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
        return std::unexpected(clefSign.error());
    }
    clef.sign = clefSign.value();

    auto staffPosition = mnxPositionedClef.clef.staffPosition;
    if (!between(staffPosition, -128, 127)) {
        return std::unexpected(std::format("staffPosition of Clef is invalid.: {}", staffPosition));
    }
    clef.staffPosition = staffPosition;

    auto time = document.timeTable.timeForMeasure(currentMeasure);
    if (mnxPositionedClef.position) {
        auto position = mnxPositionedClef.position.value();
        time += Fraction{position[0], position[1]};
    }

    clef.time = time;

    document.setClef(currentStaff, std::make_shared<ClefEvent>(clef));

    return {};
}

std::expected<void, std::string> DocumentParser::parseSequence(const MNX::Sequence &mnxSequence, size_t sequenceIndex)
{
    // TODO: Match the sequences of different measures by their MNX `voice` property, when they have one.
    if (currentStaff->voices.size() <= sequenceIndex) {
        auto voice = std::make_shared<Voice>();

        voice->id = ID::generate();

        document.addVoice(currentStaff, voice);
    }

    currentVoice = currentStaff->voices[sequenceIndex];
    currentTimeOnMeasure = Fraction{};

    for (auto mnxSequenceContent : mnxSequence.content) {
        std::string error;

        std::visit(util::overloaded{
                       [&](MNX::Event &mnxEvent) {
                           auto result = parseEvent(mnxEvent);
                           if (!result) {
                               error = result.error();
                           }
                       },
                   },
                   mnxSequenceContent);

        if (!error.empty()) {
            return std::unexpected(error);
        }
    }

    return {};
}

std::expected<void, std::string> DocumentParser::parseEvent(const MNX::Event &mnxEvent)
{
    auto convertNoteValueBase = [](std::string_view str) -> std::expected<NoteValueBase, std::string> {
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
    };

    auto noteValueBaseToFraction = [](NoteValueBase noteValueBase) -> std::expected<Fraction, std::string> {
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
    };

    auto applyDots = [](Fraction baseNote, int dots) -> Fraction {
        if (dots <= 0) {
            return baseNote;
        }

        int64_t denominator = static_cast<int64_t>(1) << dots;
        int64_t numerator = (denominator << 1) - 1;
        Fraction dotMultiplier{numerator, denominator};

        return baseNote * dotMultiplier;
    };

    currentTime = currentTimeOnMeasure + document.timeTable.timeForMeasure(currentMeasure);

    auto noteValueBase = convertNoteValueBase(mnxEvent.duration.base);
    if (!noteValueBase) {
        return std::unexpected(noteValueBase.error());
    }
    auto durationBase = noteValueBaseToFraction(noteValueBase.value());
    if (!durationBase) {
        return std::unexpected(durationBase.error());
    }

    int dots = 0;
    if (mnxEvent.duration.dots) {
        dots = mnxEvent.duration.dots.value();
        if (!between(dots, 0, 5)) {
            return std::unexpected(std::format("dots of NoteValue is invalid.: {}", dots));
        }
    }

    auto duration = applyDots(durationBase.value(), dots);

    auto noteEvent = std::make_shared<NoteEvent>();

    noteEvent->id = ID::generate();
    noteEvent->time = currentTime;
    noteEvent->duration.time = duration;
    noteEvent->duration.base = noteValueBase.value();
    noteEvent->duration.dots = dots;

    currentNoteEvent = noteEvent;

    if (mnxEvent.notes) {
        for (auto mnxNote : mnxEvent.notes.value()) {
            auto result = parseNote(mnxNote);
            if (!result) {
                return std::unexpected(result.error());
            }
        }
    }

    currentTimeOnMeasure += duration;

    document.insertEvent(currentVoice, noteEvent);

    return {};
}

std::expected<void, std::string> DocumentParser::parseNote(const MNX::Note &mnxNote)
{
    auto convertNoteStep = [](std::string_view str) -> std::expected<NoteStep, std::string> {
        static const std::unordered_map<std::string_view, NoteStep> conversion = {
            {"A", NoteStep::A},
            {"B", NoteStep::B},
            {"C", NoteStep::C},
            {"D", NoteStep::D},
            {"E", NoteStep::E},
            {"F", NoteStep::F},
            {"G", NoteStep::G},
        };

        auto it = conversion.find(str);
        if (it == conversion.end()) {
            return std::unexpected(std::format("Unknown NoteStep: {}", str));
        }

        return it->second;
    };

    auto note = std::make_shared<Note>();

    note->id = ID::generate();

    if (mnxNote.pitch.alter) {
        auto alter = mnxNote.pitch.alter.value();

        if (!between(alter, -3, 3)) {
            return std::unexpected(std::format("alter of Pitch is invalid.: {}", alter));
        }

        note->pitch.alter = alter;
    }

    auto octave = mnxNote.pitch.octave;
    if (!between(octave, -1, 9)) {
        return std::unexpected(std::format("octave of Pitch is invalid.: {}", octave));
    }
    note->pitch.octave = octave;

    auto step = convertNoteStep(mnxNote.pitch.step);
    if (!step) {
        return std::unexpected(step.error());
    }
    note->pitch.step = step.value();

    currentNoteEvent->notes.push_back(std::move(note));

    return {};
}
