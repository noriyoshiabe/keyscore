#include "Document.h"

#include <cstddef>
#include <cstdint>
#include <format>
#include <fstream>
#include <optional>

#include <nlohmann/json.hpp>
#include <nlohmann/json-schema.hpp>

#define EnumEntry(type, name, slice) \
    {type::name, &#name[slice]}

NLOHMANN_JSON_SERIALIZE_ENUM(BarlineType, {
    EnumEntry(BarlineType, regular, 0),
})

NLOHMANN_JSON_SERIALIZE_ENUM(ClefSign, {
    EnumEntry(ClefSign, C, 0),
    EnumEntry(ClefSign, F, 0),
    EnumEntry(ClefSign, G, 0),
})

NLOHMANN_JSON_SERIALIZE_ENUM(NoteValueBase, {
    EnumEntry(NoteValueBase, _1024th, 1),
    EnumEntry(NoteValueBase, _128th, 1),
    EnumEntry(NoteValueBase, _16th, 1),
    EnumEntry(NoteValueBase, _2048th, 1),
    EnumEntry(NoteValueBase, _256th, 1),
    EnumEntry(NoteValueBase, _32nd, 1),
    EnumEntry(NoteValueBase, _4096th, 1),
    EnumEntry(NoteValueBase, _512th, 1),
    EnumEntry(NoteValueBase, _64th, 1),
    EnumEntry(NoteValueBase, breve, 0),
    EnumEntry(NoteValueBase, duplexMaxima, 0),
    EnumEntry(NoteValueBase, eighth, 0),
    EnumEntry(NoteValueBase, half, 0),
    EnumEntry(NoteValueBase, longa, 0),
    EnumEntry(NoteValueBase, maxima, 0),
    EnumEntry(NoteValueBase, quarter, 0),
    EnumEntry(NoteValueBase, whole, 0),

})

NLOHMANN_JSON_SERIALIZE_ENUM(NoteStep, {
    EnumEntry(NoteStep, A, 0),
    EnumEntry(NoteStep, B, 0),
    EnumEntry(NoteStep, C, 0),
    EnumEntry(NoteStep, D, 0),
    EnumEntry(NoteStep, E, 0),
    EnumEntry(NoteStep, F, 0),
    EnumEntry(NoteStep, G, 0),
})

template <typename T>
struct nlohmann::adl_serializer<std::optional<T>> {
    static void to_json(nlohmann::json& j, const std::optional<T>& opt) {
        j = opt.has_value() ? *opt : nullptr;
    }

    static void from_json(const nlohmann::json& j, std::optional<T>& opt) {
        opt = j.is_null() ? std::optional<T>(std::nullopt) : j.get<T>();
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNXMetadata, version);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Barline, type);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TimeSignature, count, unit);

template <>
struct nlohmann::adl_serializer<MeasureGlobal> {
    static void from_json(const nlohmann::json &j, auto &v) {
        v.barline = j.value("barline", std::optional<Barline>(std::nullopt));
        v.time = j.value("time", std::optional<TimeSignature>(std::nullopt));
    }

    static void to_json(nlohmann::json &j, const auto &v) {
        if (v.barline) j["barline"] = v.barline.value();
        if (v.time) j["time"] = v.time.value();
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GlobalData, measures)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Clef, sign, staffPosition)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(PositionedClef, clef)

template <>
struct nlohmann::adl_serializer<NoteValue> {
    static void from_json(const nlohmann::json &j, auto &v) {
        v.base = j.at("base");
        v.dots = j.value("dots", std::optional<uint8_t>(std::nullopt));
    }

    static void to_json(nlohmann::json &j, const auto &v) {
        j["base"] = v.base;
        if (v.dots) j["dots"] = v.dots.value();
    }
};

template <>
struct nlohmann::adl_serializer<Pitch> {
    static void from_json(const nlohmann::json &j, auto &v) {
        v.alter = j.value("alter", std::optional<int8_t>(std::nullopt));
        v.octave = j.at("octave");
        v.step = j.at("step");
    }

    static void to_json(nlohmann::json &j, const auto &v) {
        if (v.alter) j["alter"] = v.alter.value();
        j["octave"] = v.octave;
        j["step"] = v.step;
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Note, pitch)

template <>
struct nlohmann::adl_serializer<Event> {
    static void from_json(const nlohmann::json &j, auto &v) {
        v.duration = j.at("duration");
        v.notes = j.value("notes", std::optional<std::vector<Note>>(std::nullopt));
    }

    static void to_json(nlohmann::json &j, const auto &v) {
        j["duration"] = v.duration;
        if (v.notes) j["notes"] = v.notes.value();
    }
};

template <>
struct nlohmann::adl_serializer<SequenceContent> {
    static void from_json(const nlohmann::json &j, SequenceContent &v) {
        std::string type = j.value("type", "event");

        if (type == "event") {
            v = j.get<Event>();
        }
        else {
            throw std::runtime_error("Unknown content type: " + type);
        }
    }

    static void to_json(nlohmann::json &j, const SequenceContent &v) {
        std::visit([&j](auto&& arg) {
            j = arg;
        }, v);
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Sequence, content)

template <>
struct nlohmann::adl_serializer<PartMeasure> {
    static void from_json(const nlohmann::json &j, auto &v) {
        v.clefs = j.value("clefs", std::optional<std::vector<PositionedClef>>(std::nullopt));
        v.sequences = j.at("sequences");
    }

    static void to_json(nlohmann::json &j, const auto &v) {
        if (v.clefs) j["clefs"] = v.clefs.value();
        j["sequences"] = v.sequences;
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Part, measures)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Document, mnx, global, parts)

class ErrorHandler : public nlohmann::json_schema::basic_error_handler {
public:
    std::vector<std::string> errors;

    void error(const nlohmann::json::json_pointer &ptr, const nlohmann::json &instance, const std::string &message) override {
        std::string err_msg = "location: " + ptr.to_string() + ", error: " + message;
        errors.push_back(err_msg);
    }
};

std::expected<Document, std::string> Document::load(const std::string &filepath)
{
    std::ifstream file(filepath);

    if (!file.is_open()) {
        return std::unexpected(std::format("Failed to open file.: {}", filepath));
    }

    try {
        std::ifstream schemaFile("./mnx-schema.json");
        nlohmann::json schema;
        schemaFile >> schema;

        nlohmann::json_schema::json_validator validator;
        validator.set_root_schema(schema);

        auto jsonData = nlohmann::json::parse(file);

        ErrorHandler errHandler;
        validator.validate(jsonData, errHandler);

        if (!errHandler.errors.empty()) {
            return std::unexpected(std::format("Failed to validate MNX schema. filepath={}: e={}", filepath, errHandler.errors));
        }

        return jsonData.get<Document>();
    } catch (const nlohmann::json::parse_error &e) {
        return std::unexpected(std::format("Failed to parse document. filepath={}: e={}", filepath, e.what()));
    }
}

std::string Document::dump()
{
    nlohmann::json j = *this;
    return j.dump(4);
}
