#include "DocumentReader.h"
#include "Document.h"
#include "MNX.h"
#include "Util.h"

#include <algorithm>
#include <unordered_map>
#include <format>
#include <variant>
#include <vector>
#include <cassert>

static auto between = [](auto val, auto low, auto high) {
    return low <= val && val <= high;
};

static auto includes = [](const auto& container, const auto& value) {
    return std::ranges::any_of(container, [value](const auto& x) { return x == value; });
};

std::pair<Document, std::vector<std::string>> DocumentReader::read(MNX &mnx)
{
    DocumentReader reader;
    reader.parse(mnx);
    return { std::move(reader.document), std::move(reader.errors) };
}

void DocumentReader::parse(MNX &mnx)
{
    parse(mnx.global);

    for (auto mnxPart: mnx.parts) {
        parse(mnxPart);
    }
}

void DocumentReader::parse(MNX::GlobalData &mnxGlobalData)
{
    for (auto mnxMeasureGlobal: mnxGlobalData.measures) {
        parse(mnxMeasureGlobal);
    }
}

void DocumentReader::parse(MNX::MeasureGlobal &mnxMeasureGlobal)
{
    auto convertBarLine = [](std::string_view str) -> std::expected<BarlineType, std::string> {
        static const std::unordered_map<std::string_view, BarlineType> conversion = {
            {"regular", BarlineType::regular},
        };

        auto it = conversion.find(str);
        if (it == conversion.end()) {
            return std::unexpected(std::format("Unknown BarlineType: {}", str));
        }

        return it->second;
    };

    MeasureGlobal measureGlobal;

    if (mnxMeasureGlobal.barline) {
        auto barline = convertBarLine(mnxMeasureGlobal.barline.value().type);
        if (!barline) {
            errors.push_back(barline.error());
        }
        else {
            measureGlobal.barline = Barline{ .type = barline.value() };
        }
    }

    if (mnxMeasureGlobal.time) {
        auto count = mnxMeasureGlobal.time.value().count;
        auto unit = mnxMeasureGlobal.time.value().unit;
        auto hasError = false;

        if (!between(count, 1, 255)) {
            errors.push_back(std::format("count of time signature is invalid.: {}", count));
            hasError = true;
        }

        static const int validUnits[] = {1, 2, 4, 8, 16, 32, 64, 128};
        if (!includes(validUnits, unit)) {
            errors.push_back(std::format("unit of time signature is invalid.: {}", count));
            hasError = true;
        }

        if (!hasError) {
            measureGlobal.time = TimeSignature{
                .count = static_cast<uint8_t>(count),
                .unit = static_cast<uint8_t>(unit),
            };
        }
    }

    document.global.measures.push_back(measureGlobal);
}

void DocumentReader::parse(MNX::Part &mnxPart)
{
    Part part;

    for (auto mnxPartMeasure : mnxPart.measures) {
        parse(mnxPartMeasure, part);
    }

    document.parts.push_back(part);
}

void DocumentReader::parse(MNX::PartMeasure &mnxPartMeasure, Part &part)
{
    PartMeasure partMeasure;

    if (mnxPartMeasure.clefs) {
        partMeasure.clefs = std::vector<PositionedClef>{};

        for (auto mnxPositionedClef : mnxPartMeasure.clefs.value()) {
            parse(mnxPositionedClef, partMeasure);
        }
    }

    for (auto mnxSequence : mnxPartMeasure.sequences) {
        parse(mnxSequence, partMeasure);
    }

    part.measures.push_back(partMeasure);
}

void DocumentReader::parse(MNX::PositionedClef &mnxPositionedClef, PartMeasure &partMeasure)
{
    assert(partMeasure.clefs.has_value());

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

    PositionedClef positionedClef;

    auto clefSign = convertClefSign(mnxPositionedClef.clef.sign);
    if (!clefSign) {
        errors.push_back(clefSign.error());
        return;
    }

    positionedClef.clef.sign = clefSign.value();

    auto staffPosition = mnxPositionedClef.clef.staffPosition;
    if (!between(staffPosition, -128, 127)) {
        errors.push_back(std::format("staffPosition of Clef is invalid.: {}", staffPosition));
        return;
    }

    positionedClef.clef.staffPosition = staffPosition;

    partMeasure.clefs->push_back(positionedClef);
}

void DocumentReader::parse(MNX::Sequence &mnxSequence, PartMeasure &partMeasure)
{
    Sequence sequence;

    for (auto mnxSequenceContent : mnxSequence.content) {
        std::visit(util::overloaded {
            [&](MNX::Event &mnxEvent) {
                parse(mnxEvent, sequence);
            },
        }, mnxSequenceContent);
    }

    partMeasure.sequences.push_back(sequence);
}

void DocumentReader::parse(MNX::Event &mnxEvent, Sequence &sequence)
{
    auto convertNoteValueBase = [](std::string_view str) -> std::expected<NoteValueBase, std::string> {
        static const std::unordered_map<std::string_view, NoteValueBase> conversion = {
            {"1024th", NoteValueBase::_1024th},
            {"128th", NoteValueBase::_128th},
            {"16th", NoteValueBase::_16th},
            {"2048th", NoteValueBase::_2048th},
            {"256th", NoteValueBase::_256th},
            {"32nd", NoteValueBase::_32nd},
            {"4096th", NoteValueBase::_4096th},
            {"512th", NoteValueBase::_512th},
            {"64th", NoteValueBase::_64th},
            {"breve", NoteValueBase::breve},
            {"duplexMaxima", NoteValueBase::duplexMaxima},
            {"eighth", NoteValueBase::eighth},
            {"half", NoteValueBase::half},
            {"longa", NoteValueBase::longa},
            {"maxima", NoteValueBase::maxima},
            {"quarter", NoteValueBase::quarter},
            {"whole", NoteValueBase::whole},
        };

        auto it = conversion.find(str);
        if (it == conversion.end()) {
            return std::unexpected(std::format("Unknown NoteValueBase: {}", str));
        }

        return it->second;
    };

    Event event;

    auto noteValueBase = convertNoteValueBase(mnxEvent.duration.base);
    if (!noteValueBase) {
        errors.push_back(noteValueBase.error());
        return;
    }

    event.duration.base = noteValueBase.value();

    if (mnxEvent.duration.dots) {
        auto dots = mnxEvent.duration.dots.value();
        if (!between(dots, 0, 5)) {
            errors.push_back(std::format("dots of NoteValue is invalid.: {}", dots));
            return;
        }

        event.duration.dots = dots;
    }

    if (mnxEvent.notes) {
        event.notes = std::vector<Note>{};

        for (auto mnxNote : mnxEvent.notes.value()) {
            parse(mnxNote, event);
        }
    }

    sequence.content.push_back(event);
}

void DocumentReader::parse(MNX::Note &mnxNote, Event &event)
{
    assert(event.notes.has_value());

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

    Note note;

    if (mnxNote.pitch.alter) {
        auto alter = mnxNote.pitch.alter.value();

        if (!between(alter, -3, 3)) {
            errors.push_back(std::format("alter of Pitch is invalid.: {}", alter));
            return;
        }

        note.pitch.alter = alter;
    }

    auto octave = mnxNote.pitch.octave;
    if (!between(octave, -1, 9)) {
        errors.push_back(std::format("octave of Pitch is invalid.: {}", octave));
        return;
    }

    auto step = convertNoteStep(mnxNote.pitch.step);
    if (!step) {
        errors.push_back(step.error());
        return;
    }

    note.pitch.step = step.value();

    event.notes->push_back(note);
}
