#include "MNX.h"

#include "Util.h"

#include <nlohmann/json-schema.hpp>
#include <nlohmann/json.hpp>

#include <array>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

template <typename T>
struct nlohmann::adl_serializer<std::optional<T>> {
    static void to_json(nlohmann::json &j, const std::optional<T> &opt)
    {
        j = opt.has_value() ? *opt : nullptr;
    }

    static void from_json(const nlohmann::json &j, std::optional<T> &opt)
    {
        opt = j.is_null() ? std::optional<T>(std::nullopt) : j.get<T>();
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::MNXMetadata, version);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::Barline, type);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::KeySignature, fifths);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::TimeSignature, count, unit);

template <>
struct nlohmann::adl_serializer<MNX::MeasureGlobal> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.barline = j.value("barline", std::optional<MNX::Barline>(std::nullopt));
        v.key = j.value("key", std::optional<MNX::KeySignature>(std::nullopt));
        v.time = j.value("time", std::optional<MNX::TimeSignature>(std::nullopt));
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        j = nlohmann::json::object();
        if (v.barline)
            j["barline"] = v.barline.value();
        if (v.key)
            j["key"] = v.key.value();
        if (v.time)
            j["time"] = v.time.value();
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::GlobalData, measures)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::Clef, sign, staffPosition)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::RhythmicPosition, fraction)

template <>
struct nlohmann::adl_serializer<MNX::PositionedClef> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.clef = j.at("clef");
        v.position = j.value("position", std::optional<MNX::RhythmicPosition>(std::nullopt));
        v.staff = j.value("staff", std::optional<int>(std::nullopt));
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        j["clef"] = v.clef;
        if (v.position)
            j["position"] = v.position.value();
        if (v.staff)
            j["staff"] = v.staff.value();
    }
};

template <>
struct nlohmann::adl_serializer<MNX::NoteValue> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.base = j.at("base");
        v.dots = j.value("dots", std::optional<uint8_t>(std::nullopt));
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        j["base"] = v.base;
        if (v.dots)
            j["dots"] = v.dots.value();
    }
};

template <>
struct nlohmann::adl_serializer<MNX::Pitch> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.alter = j.value("alter", std::optional<int8_t>(std::nullopt));
        v.octave = j.at("octave");
        v.step = j.at("step");
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        if (v.alter)
            j["alter"] = v.alter.value();
        j["octave"] = v.octave;
        j["step"] = v.step;
    }
};

template <>
struct nlohmann::adl_serializer<MNX::Tie> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.target = j.value("target", std::optional<std::string>(std::nullopt));
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        j = nlohmann::json::object();
        if (v.target)
            j["target"] = v.target.value();
    }
};

template <>
struct nlohmann::adl_serializer<MNX::NoteTab> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.string = j.at("string");
        v.fret = j.value("fret", std::optional<int>(std::nullopt));
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        j["string"] = v.string;
        if (v.fret)
            j["fret"] = v.fret.value();
    }
};

template <>
struct nlohmann::adl_serializer<MNX::Note> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.id = j.value("id", std::optional<std::string>(std::nullopt));
        v.pitch = j.at("pitch");
        v.ties = j.value("ties", std::optional<std::vector<MNX::Tie>>(std::nullopt));
        v.tab = j.value("tab", std::optional<MNX::NoteTab>(std::nullopt));
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        if (v.id)
            j["id"] = v.id.value();
        j["pitch"] = v.pitch;
        if (v.ties)
            j["ties"] = v.ties.value();
        if (v.tab)
            j["tab"] = v.tab.value();
    }
};

template <>
struct nlohmann::adl_serializer<MNX::Rest> {
    static void from_json(const nlohmann::json &, auto &) {}

    static void to_json(nlohmann::json &j, const auto &)
    {
        j = nlohmann::json::object();
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::Slur, target)

template <>
struct nlohmann::adl_serializer<MNX::Event> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.id = j.value("id", std::optional<std::string>(std::nullopt));
        v.duration = j.at("duration");
        v.notes = j.value("notes", std::optional<std::vector<MNX::Note>>(std::nullopt));
        v.rest = j.value("rest", std::optional<MNX::Rest>(std::nullopt));
        v.slurs = j.value("slurs", std::optional<std::vector<MNX::Slur>>(std::nullopt));
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        if (v.id)
            j["id"] = v.id.value();
        j["duration"] = v.duration;
        if (v.notes)
            j["notes"] = v.notes.value();
        if (v.rest)
            j["rest"] = v.rest.value();
        if (v.slurs)
            j["slurs"] = v.slurs.value();
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::NoteValueQuantity, duration, multiple)

template <>
struct nlohmann::adl_serializer<MNX::SequenceContent> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        std::string type = j.value("type", "event");

        if (type == "event") {
            v = j.get<MNX::Event>();
        }
        else if (type == "grace") {
            v = MNX::Grace{};
        }
        else if (type == "tuplet") {
            auto tuplet = MNX::Tuplet{j.at("inner").get<MNX::NoteValueQuantity>(), j.at("outer").get<MNX::NoteValueQuantity>(), {}};
            for (auto &content : j.at("content")) {
                if (content.value("type", "event") == "event") {
                    tuplet.content.push_back(content.get<MNX::Event>());
                }
            }
            v = tuplet;
        }
        else if (type == "tremolo") {
            v = MNX::MultiNoteTremolo{j.at("outer").get<MNX::NoteValueQuantity>()};
        }
        else if (type == "space") {
            v = MNX::Space{j.at("duration").get<std::array<int64_t, 2>>()};
        }
        else {
            throw std::runtime_error("Unknown content type: " + type);
        }
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        std::visit(util::overloaded{
                       [&](const MNX::Event &event) { j = event; },
                       [&](const MNX::Grace &) { j = {{"type", "grace"}}; },
                       [&](const MNX::Tuplet &tuplet) { j = {{"type", "tuplet"}, {"inner", tuplet.inner}, {"outer", tuplet.outer}, {"content", tuplet.content}}; },
                       [&](const MNX::MultiNoteTremolo &tremolo) { j = {{"type", "tremolo"}, {"outer", tremolo.outer}}; },
                       [&](const MNX::Space &space) { j = {{"type", "space"}, {"duration", space.duration}}; },
                   },
                   v);
    }
};

template <>
struct nlohmann::adl_serializer<MNX::FullMeasureRest> {
    static void from_json(const nlohmann::json &, auto &) {}

    static void to_json(nlohmann::json &j, const auto &)
    {
        j = nlohmann::json::object();
    }
};

template <>
struct nlohmann::adl_serializer<MNX::Sequence> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.content = j.at("content");
        v.fullMeasure = j.value("fullMeasure", std::optional<MNX::FullMeasureRest>(std::nullopt));
        v.staff = j.value("staff", std::optional<int>(std::nullopt));
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        j["content"] = v.content;
        if (v.fullMeasure)
            j["fullMeasure"] = v.fullMeasure.value();
        if (v.staff)
            j["staff"] = v.staff.value();
    }
};

template <>
struct nlohmann::adl_serializer<MNX::StringConfig> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.strings.clear();
        for (auto &string : j.at("strings")) {
            v.strings.push_back(string.at("pitch"));
        }
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        j["strings"] = nlohmann::json::array();
        for (auto &pitch : v.strings) {
            j["strings"].push_back({{"pitch", pitch}});
        }
    }
};

template <>
struct nlohmann::adl_serializer<MNX::PositionedStringConfig> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.config = j.at("config");
        v.position = j.value("position", std::optional<MNX::RhythmicPosition>(std::nullopt));
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        j["config"] = v.config;
        if (v.position)
            j["position"] = v.position.value();
    }
};

template <>
struct nlohmann::adl_serializer<MNX::PartMeasure> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.clefs = j.value("clefs", std::optional<std::vector<MNX::PositionedClef>>(std::nullopt));
        v.stringConfigs = j.value("stringConfigs", std::optional<std::vector<MNX::PositionedStringConfig>>(std::nullopt));
        v.sequences = j.at("sequences");
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        if (v.clefs)
            j["clefs"] = v.clefs.value();
        if (v.stringConfigs)
            j["stringConfigs"] = v.stringConfigs.value();
        j["sequences"] = v.sequences;
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::Interval, halfSteps, staffDistance)

template <>
struct nlohmann::adl_serializer<MNX::PartTransposition> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.interval = j.at("interval");
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        j["interval"] = v.interval;
    }
};

template <>
struct nlohmann::adl_serializer<MNX::Part> {
    static void from_json(const nlohmann::json &j, auto &v)
    {
        v.staves = j.value("staves", std::optional<int>(std::nullopt));
        v.transposition = j.value("transposition", std::optional<MNX::PartTransposition>(std::nullopt));
        // The vendor data of others is not read, and is lost on save.
        v.staffNotations = j.value(nlohmann::json::json_pointer("/_x/keyscore/staffNotations"), std::optional<std::vector<std::string>>(std::nullopt));
        v.measures = j.at("measures");
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        if (v.staves)
            j["staves"] = v.staves.value();
        if (v.transposition)
            j["transposition"] = v.transposition.value();
        if (v.staffNotations)
            j["_x"]["keyscore"]["staffNotations"] = v.staffNotations.value();
        j["measures"] = v.measures;
    }
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX, mnx, global, parts)

namespace {

class ErrorHandler : public nlohmann::json_schema::basic_error_handler {
public:
    std::vector<std::string> errors;

    void error(const nlohmann::json::json_pointer &ptr, const nlohmann::json &instance, const std::string &message) override
    {
        std::string err_msg = "location: " + ptr.to_string() + ", error: " + message;
        errors.push_back(err_msg);
    }
};

}

std::expected<MNX, std::string> MNX::load(const std::filesystem::path &filepath, const std::filesystem::path &schemaPath)
{
    std::ifstream file(filepath);

    if (!file.is_open()) {
        return std::unexpected(std::format("Failed to open file.: {}", util::utf8(filepath)));
    }

    try {
        std::ifstream schemaFile(schemaPath);
        nlohmann::json schema;
        schemaFile >> schema;

        nlohmann::json_schema::json_validator validator;
        validator.set_root_schema(schema);

        auto jsonData = nlohmann::json::parse(file);

        ErrorHandler errHandler;
        validator.validate(jsonData, errHandler);

        if (!errHandler.errors.empty()) {
            return std::unexpected(std::format("Failed to validate MNX schema. filepath={}: e={}", util::utf8(filepath), util::join(errHandler.errors, ", ")));
        }

        return jsonData.get<MNX>();
    }
    catch (const nlohmann::json::parse_error &e) {
        return std::unexpected(std::format("Failed to parse document. filepath={}: e={}", util::utf8(filepath), e.what()));
    }
    // The schema should rule these out, but a value can still not fit the C++ type it is read into.
    catch (const nlohmann::json::exception &e) {
        return std::unexpected(std::format("Failed to read document. filepath={}: e={}", util::utf8(filepath), e.what()));
    }
}

std::string MNX::dump() const
{
    nlohmann::json j = *this;
    return j.dump(4);
}

// Writes to a file next to the target, then renames it over the target.
// So a failed save leaves the old file as it was.
// A link is followed, so the file that it points to is replaced, and the link stays.
// The new file takes the permissions of the old one.
// Its owner, ACLs and extended attributes are not kept, and a hard link to the old file keeps the old content.
std::expected<void, std::string> MNX::save(const std::filesystem::path &filepath) const
{
    std::error_code error;
    // It follows the links, and keeps the path of a file that does not exist yet.
    auto target = std::filesystem::weakly_canonical(filepath, error);
    if (error) {
        return std::unexpected(std::format("Failed to resolve path.: {}: {}", util::utf8(filepath), error.message()));
    }

    auto tempPath = target;
    tempPath += ".keyscore-tmp";
    {
        std::ofstream file(tempPath);
        if (!file.is_open()) {
            return std::unexpected(std::format("Failed to open file.: {}", util::utf8(tempPath)));
        }

        file << dump() << '\n';
        file.close();
        if (!file) {
            std::error_code ignored;
            std::filesystem::remove(tempPath, ignored);
            return std::unexpected(std::format("Failed to write file.: {}", util::utf8(tempPath)));
        }
    }

    // A failure here leaves the new file with the default permissions, which is better than no save.
    if (auto oldStatus = std::filesystem::status(target, error); !error && std::filesystem::exists(oldStatus)) {
        std::filesystem::permissions(tempPath, oldStatus.permissions(), error);
    }

    std::filesystem::rename(tempPath, target, error);
    if (error) {
        std::error_code ignored;
        std::filesystem::remove(tempPath, ignored);
        return std::unexpected(std::format("Failed to replace file.: {}: {}", util::utf8(target), error.message()));
    }
    return {};
}
