#include "MNX.h"

#include "Util.h"

#include <nlohmann/json.hpp>

#include <array>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

#ifdef __APPLE__
#include <copyfile.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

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
        v.kitNotes = j.contains("kitNotes");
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
            v = MNX::UnknownContent{type};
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
                       [&](const MNX::UnknownContent &content) { j = {{"type", content.type}}; },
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
        v.name = j.value("name", std::optional<std::string>(std::nullopt));
        v.shortName = j.value("shortName", std::optional<std::string>(std::nullopt));
        v.staves = j.value("staves", std::optional<int>(std::nullopt));
        v.transposition = j.value("transposition", std::optional<MNX::PartTransposition>(std::nullopt));
        // The vendor data of others is not read, and is lost on save.
        v.staffNotations = j.value(nlohmann::json::json_pointer("/_x/keyscore/staffNotations"), std::optional<std::vector<std::string>>(std::nullopt));
        v.measures = j.at("measures");
    }

    static void to_json(nlohmann::json &j, const auto &v)
    {
        if (v.name)
            j["name"] = v.name.value();
        if (v.shortName)
            j["shortName"] = v.shortName.value();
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

std::expected<MNX, std::string> MNX::load(const std::filesystem::path &filepath)
{
    std::ifstream file(filepath);

    if (!file.is_open()) {
        return std::unexpected(std::format("Failed to open file.: {}", util::utf8(filepath)));
    }

    try {
        return nlohmann::json::parse(file).get<MNX>();
    }
    catch (const nlohmann::json::parse_error &e) {
        return std::unexpected(std::format("Failed to parse document. filepath={}: e={}", util::utf8(filepath), e.what()));
    }
    // A value that does not fit the C++ type it is read into, or a property that is missing.
    // JSON_DIAGNOSTICS puts the JSON pointer of the value in the message.
    catch (const nlohmann::json::exception &e) {
        return std::unexpected(std::format("Failed to read document. filepath={}: e={}", util::utf8(filepath), e.what()));
    }
}

std::string MNX::dump() const
{
    nlohmann::json j = *this;
    return j.dump(4);
}

namespace {

// Gives the new file what the old one has besides its content, before the new one takes its place.
// A failure leaves the new file without it, which is better than no save.
void copyAttributes(const std::filesystem::path &from, const std::filesystem::path &to)
{
    std::error_code error;
    if (auto status = std::filesystem::status(from, error); !error) {
        std::filesystem::permissions(to, status.permissions(), error);
    }
#ifdef __APPLE__
    copyfile(from.c_str(), to.c_str(), nullptr, COPYFILE_ACL | COPYFILE_XATTR);
    // Only root can give a file to another user, so a file of another user is saved as the file of the user who saves it.
    // The group is set apart from the owner, so that it stays when the owner cannot.
    if (struct stat old; stat(from.c_str(), &old) == 0) {
        chown(to.c_str(), -1, old.st_gid);
        chown(to.c_str(), old.st_uid, -1);
    }
#else
    // TODO: Keep the owner, the ACLs and the extended attributes on Linux and Windows, after the checks on those systems.
#endif
}

std::expected<void, std::string> write(const std::filesystem::path &path, const std::string &content)
{
    std::ofstream file(path);
    if (!file.is_open()) {
        return std::unexpected(std::format("Failed to open file.: {}", util::utf8(path)));
    }
    file << content;
    file.close();
    if (!file) {
        return std::unexpected(std::format("Failed to write file.: {}", util::utf8(path)));
    }
    return {};
}

} // namespace

// Writes to a file next to the target, then renames it over the target.
// So a failed save leaves the old file as it was.
// A link is followed, so the file that it points to is replaced, and the link stays.
// A file with hard links is written in place instead, so that every link has the new content, as GLib and Vim do.
// A failed write can then leave it broken.
// See docs/decisions/0065-keep-attributes-and-hard-links.md.
std::expected<void, std::string> MNX::save(const std::filesystem::path &filepath) const
{
    std::error_code error;
    // It follows the links, and keeps the path of a file that does not exist yet.
    auto target = std::filesystem::weakly_canonical(filepath, error);
    if (error) {
        return std::unexpected(std::format("Failed to resolve path.: {}: {}", util::utf8(filepath), error.message()));
    }

    auto content = dump() + '\n';
    auto exists = std::filesystem::exists(target, error);
    if (exists && std::filesystem::hard_link_count(target, error) > 1 && !error) {
        return write(target, content);
    }

    auto tempPath = target;
    tempPath += ".keyscore-tmp";
    if (auto written = write(tempPath, content); !written) {
        std::error_code ignored;
        std::filesystem::remove(tempPath, ignored);
        return written;
    }
    if (exists) {
        copyAttributes(target, tempPath);
    }

    std::filesystem::rename(tempPath, target, error);
    if (error) {
        std::error_code ignored;
        std::filesystem::remove(tempPath, ignored);
        return std::unexpected(std::format("Failed to replace file.: {}: {}", util::utf8(target), error.message()));
    }
    return {};
}
