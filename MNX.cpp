#include "MNX.h"

#include <format>
#include <fstream>

#include <nlohmann/json.hpp>
using json = nlohmann::json;

namespace nlohmann {
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::MNXMetadata, version);
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::Barline, type);
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::TimeSignature, count, unit);

    template <> struct adl_serializer<MNX::MeasureGlobal> {
        static void from_json(const json &j, auto &v) {
            if (j.contains("barline") && !j["barline"].is_null()) {
                v.barline = j.at("barline");
            }
            if (j.contains("time") && !j["time"].is_null()) {
                v.time = j.at("time");
            }
        }

        static void to_json(json &j, const auto &v) {
            if (v.barline) {
                j["barline"] = v.barline.value();
            }
            if (v.time) {
                j["time"] = v.time.value();
            }
        }
    };

    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::GlobalData, measures)
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::Clef, sign, staffPosition)
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::PositionedClef, clef)

    template <> struct adl_serializer<MNX::NoteValue> {
        static void from_json(const json &j, auto &v) {
            v.base = j.at("base");

            if (j.contains("dots") && !j["dots"].is_null()) {
                v.dots = j.at("dots");
            }
        }

        static void to_json(json &j, const MNX::NoteValue &v) {
            j["base"] = v.base;

            if (v.dots) {
                j["dots"] = v.dots.value();
            }
        }
    };

    template <> struct adl_serializer<MNX::Pitch> {
        static void from_json(const json &j, MNX::Pitch &v) {
            if (j.contains("alter") && !j["alter"].is_null()) {
                v.alter = j.at("alter");
            }

            v.octave = j.at("octave");
            v.step = j.at("step");
        }

        static void to_json(json &j, const MNX::Pitch &v) {
            if (v.alter) {
                j["alter"] = v.alter.value();
            }

            j["octave"] = v.octave;
            j["step"] = v.step;
        }
    };

    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::Note, pitch)

    template <> struct adl_serializer<MNX::Event> {
        static void from_json(const json &j, MNX::Event &v) {
            v.duration = j.at("duration");

            if (j.contains("notes") && !j["notes"].is_null()) {
                v.notes = j.at("notes");
            }
        }

        static void to_json(json &j, const MNX::Event &v) {
            j["duration"] = v.duration;

            if (v.notes) {
                j["notes"] = v.notes.value();
            }
        }
    };

    template <>
    struct adl_serializer<MNX::SequenceContent> {
        static void from_json(const json &j, MNX::SequenceContent &v) {
            std::string type = j.value("type", "event");

            if (type == "event") {
                v = j.get<MNX::Event>();
            }
            else {
                throw std::runtime_error("Unknown content type: " + type);
            }
        }

        static void to_json(json &j, const MNX::SequenceContent &v) {
            std::visit([&j](auto&& arg) {
                j = arg;
            }, v);
        }
    };

    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::Sequence, content)

    template <> struct adl_serializer<MNX::PartMeasure> {
        static void from_json(const json &j, MNX::PartMeasure &v) {
            if (j.contains("clefs") && !j["clefs"].is_null()) {
                v.clefs = j.at("clefs");
            }

            v.sequences = j.at("sequences");
        }

        static void to_json(json &j, const MNX::PartMeasure &v) {
            if (v.clefs) {
                j["clefs"] = v.clefs.value();
            }

            j["sequences"] = v.sequences;
        }
    };

    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX::Part, measures)
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MNX, mnx, global, parts)
}

std::expected<MNX, std::string> MNX::load(const std::string &filepath)
{
    std::ifstream file(filepath);

    if (!file.is_open()) {
        return std::unexpected(std::format("Failed to open mnx file.: {}", filepath));
    }

    try {
        return json::parse(file).get<MNX>();
    } catch (const json::parse_error &e) {
        return std::unexpected(std::format("Failed to parse mnx file. filepath={}: e={}", filepath, e.what()));
    }
}

std::string MNX::dump()
{
    json j = *this;
    return j.dump(4);
}
