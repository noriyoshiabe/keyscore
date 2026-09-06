#include "Document.h"
#include "MNX.h"
#include "Util.h"

#include <expected>
#include <format>
#include <memory>
#include <print>
#include <unordered_map>
#include <algorithm>
#include <unordered_set>

static auto between = [](auto val, auto low, auto high) {
    return low <= val && val <= high;
};

static auto includes = [](const auto& container, const auto& value) {
    return std::ranges::any_of(container, [value](const auto& x) { return x == value; });
};

class DocumentParser {
public:
    static std::expected<Document, std::string> parseFromFile(const std::string &filepath);

private:
    DocumentParser(const MNX &mnx) : mnx(mnx) {}

    const MNX &mnx;
    Document document;

    std::expected<Document, std::string> parse();
    std::expected<void, std::string> parseGlobal();
    std::expected<std::unique_ptr<MeasureGlobal>, std::string> parseMeasureGlobal(const MNX::MeasureGlobal &mnxMeasureGlobal);
    std::expected<void, std::string> parseParts();
    std::expected<std::unique_ptr<Part>, std::string> parsePart(const MNX::Part &mnxPart);
    std::expected<std::unique_ptr<PartMeasure>, std::string> parsePartMeasure(const MNX::PartMeasure &mnxPartMeasure);
    std::expected<std::unique_ptr<PositionedClef>, std::string> parsePositionedClef(const MNX::PositionedClef &mnxPositionedClef);
    std::expected<std::unique_ptr<Sequence>, std::string> parseSequence(const MNX::Sequence &mnxSequence);
    std::expected<std::unique_ptr<Event>, std::string> parseEvent(const MNX::Event &mnxEvent);
    std::expected<std::unique_ptr<Note>, std::string> parseNote(const MNX::Note &mnxNote);
};

std::expected<Document, std::string> DocumentParser::parseFromFile(const std::string &filepath)
{
    auto mnx = MNX::load("./HelloWorld.mnx");
    if (!mnx) {
        return std::unexpected<std::string>(std::format("MNX::load() failed.: {}", mnx.error()));
    }

    std::println(stderr, "{}", mnx.value().dump());

    return DocumentParser(mnx.value()).parse();
}

std::expected<Document, std::string> DocumentParser::parse()
{
    if (auto result = parseGlobal(); !result) {
        return std::unexpected<std::string>(result.error());
    }
    if (auto result = parseParts(); !result) {
        return std::unexpected<std::string>(result.error());
    }

    return std::move(document);
}

std::expected<void, std::string> DocumentParser::parseGlobal()
{
    int index = 0;
    MeasureGlobal *prev = nullptr;

    for (auto mnxMeasureGlobal: mnx.global.measures) {
        auto result = parseMeasureGlobal(mnxMeasureGlobal);
        if (!result) {
            return std::unexpected<std::string>(result.error());
        }

        auto current = std::move(result.value());
        current->index = index++;

        current->prev = prev;
        if (prev) {
            prev->next = current.get();
        }
        prev = current.get();

        document.global.measures.push_back(std::move(current));
    }

    return {};
}

std::expected<std::unique_ptr<MeasureGlobal>, std::string> DocumentParser::parseMeasureGlobal(const MNX::MeasureGlobal &mnxMeasureGlobal)
{
    auto convertBarLine = [](std::string_view str) -> std::expected<BarlineType, std::string> {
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

    auto measureGlobal = std::make_unique<MeasureGlobal>();

    if (mnxMeasureGlobal.barline) {
        auto barline = convertBarLine(mnxMeasureGlobal.barline.value().type);
        if (!barline) {
            return std::unexpected(barline.error());
        }
        else {
            measureGlobal->barline = barline.value();
        }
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

        measureGlobal->time = TimeSignature{
            .count = static_cast<uint8_t>(count),
            .unit = static_cast<uint8_t>(unit),
        };
    }

    return measureGlobal;
}

std::expected<void, std::string> DocumentParser::parseParts()
{
    int index = 0;
    Part *prev = nullptr;

    for (auto mnxPart: mnx.parts) {
        auto result = parsePart(mnxPart);
        if (!result) {
            return std::unexpected<std::string>(result.error());
        }

        auto current = std::move(result.value());
        current->index = index++;

        current->prev = prev;
        if (prev) {
            prev->next = current.get();
        }
        prev = current.get();

        document.parts.push_back(std::move(current));
    }

    return {};
}

std::expected<std::unique_ptr<Part>, std::string> DocumentParser::parsePart(const MNX::Part &mnxPart)
{
    auto part = std::make_unique<Part>();

    int index = 0;
    PartMeasure *prev = nullptr;

    for (auto mnxPartMeasure : mnxPart.measures) {
        auto result = parsePartMeasure(mnxPartMeasure);
        if (!result) {
            return std::unexpected<std::string>(result.error());
        }

        auto current = std::move(result.value());
        current->index = index++;

        current->prev = prev;
        if (prev) {
            prev->next = current.get();
        }
        prev = current.get();

        current.get()->parent = part.get();

        part->measures.push_back(std::move(current));
    }

    return part;
}

std::expected<std::unique_ptr<PartMeasure>, std::string> DocumentParser::parsePartMeasure(const MNX::PartMeasure &mnxPartMeasure)
{
    auto partMeasure = std::make_unique<PartMeasure>();

    int index = 0;

    if (mnxPartMeasure.clefs) {
        for (auto mnxPositionedClef : mnxPartMeasure.clefs.value()) {
            auto result = parsePositionedClef(mnxPositionedClef);
            if (!result) {
                return std::unexpected<std::string>(result.error());
            }

            auto current = std::move(result.value());
            current.get()->index = index++;
            current.get()->parent = partMeasure.get();

            partMeasure->clefs.push_back(std::move(current));
        }
    }

    index = 0;

    for (auto mnxSequence : mnxPartMeasure.sequences) {
        auto result = parseSequence(mnxSequence);
        if (!result) {
            return std::unexpected<std::string>(result.error());
        }

        auto current = std::move(result.value());
        current.get()->index = index++;
        current.get()->parent = partMeasure.get();

        partMeasure->sequences.push_back(std::move(current));
    }

    return partMeasure;

}

std::expected<std::unique_ptr<PositionedClef>, std::string> DocumentParser::parsePositionedClef(const MNX::PositionedClef &mnxPositionedClef)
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

    auto positionedClef = std::make_unique<PositionedClef>();

    auto clefSign = convertClefSign(mnxPositionedClef.clef.sign);
    if (!clefSign) {
        return std::unexpected(clefSign.error());
    }

    positionedClef->clef.sign = clefSign.value();

    auto staffPosition = mnxPositionedClef.clef.staffPosition;
    if (!between(staffPosition, -128, 127)) {
        return std::unexpected(std::format("staffPosition of Clef is invalid.: {}", staffPosition));
    }
    positionedClef->clef.staffPosition = staffPosition;

    if (mnxPositionedClef.position) {
        positionedClef->position = mnxPositionedClef.position.value();
    }

    return positionedClef;
}

std::expected<std::unique_ptr<Sequence>, std::string> DocumentParser::parseSequence(const MNX::Sequence &mnxSequence)
{
    auto sequence = std::make_unique<Sequence>();

    int index = 0;
    SequenceContent *prev = nullptr;

    for (auto mnxSequenceContent : mnxSequence.content) {
        std::string error;
        std::unique_ptr<SequenceContent> current;

        std::visit(util::overloaded {
            [&](MNX::Event &mnxEvent) {
                auto result = parseEvent(mnxEvent);
                if (!result) {
                    error = result.error();
                }
                current = std::move(result.value());
            },
        }, mnxSequenceContent);

        if (!error.empty()) {
            return std::unexpected(error);
        }

        current->index = index++;

        current->prev = prev;
        if (prev) {
            prev->next = current.get();
        }
        prev = current.get();

        current->parent = sequence.get();

        sequence->content.push_back(std::move(current));
    }

    return sequence;
}

std::expected<std::unique_ptr<Event>, std::string> DocumentParser::parseEvent(const MNX::Event &mnxEvent)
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

    auto event = std::make_unique<Event>();

    auto noteValueBase = convertNoteValueBase(mnxEvent.duration.base);
    if (!noteValueBase) {
        return std::unexpected(noteValueBase.error());
    }
    event->duration.base = noteValueBase.value();

    if (mnxEvent.duration.dots) {
        auto dots = mnxEvent.duration.dots.value();
        if (!between(dots, 0, 5)) {
            return std::unexpected(std::format("dots of NoteValue is invalid.: {}", dots));
        }
        event->duration.dots = dots;
    }

    int index = 0;

    if (mnxEvent.notes) {
        for (auto mnxNote : mnxEvent.notes.value()) {
            auto result = parseNote(mnxNote);
            auto current = std::move(result.value());
            current->index = index++;
            current->parent = event.get();
            event->notes.push_back(std::move(current));
        }
    }

    return event;
}

std::expected<std::unique_ptr<Note>, std::string> DocumentParser::parseNote(const MNX::Note &mnxNote)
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

    auto note = std::make_unique<Note>();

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

    auto step = convertNoteStep(mnxNote.pitch.step);
    if (!step) {
        return std::unexpected(step.error());
    }

    note->pitch.step = step.value();

    return note;
}

std::expected<Document, std::string> Document::fromFile(const std::string &filepath)
{
    return DocumentParser::parseFromFile(filepath);
}
