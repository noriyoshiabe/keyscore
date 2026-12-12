#include "ParseWarning.h"

#include "Util.h"

#include <format>
#include <stdexcept>
#include <string>
#include <vector>

std::string parseWarningMessage(ParseWarningKind kind)
{
    switch (kind) {
    case ParseWarningKind::UnknownContent:
        return "Content of an unknown type is skipped, and the notes after it may come early";
    case ParseWarningKind::GraceNotes:
        return "Grace notes are skipped";
    case ParseWarningKind::Tremolos:
        return "Tremolos are skipped, and drawn as rests";
    case ParseWarningKind::Spaces:
        return "Spaces are drawn as rests";
    case ParseWarningKind::KitNotes:
        return "The notes of a drum kit are skipped, and drawn as rests";
    case ParseWarningKind::ExtraVoices:
        return "Voices beyond the fourth of a staff are skipped";
    case ParseWarningKind::SkippedTies:
        return "Ties that Keyscore cannot keep, such as to another voice or to let a note ring, are skipped";
    case ParseWarningKind::SkippedSlurs:
        return "Slurs that Keyscore cannot keep, such as to another voice, are skipped";
    case ParseWarningKind::UnknownBarline:
        return "A barline of an unknown type is drawn as a regular barline";
    case ParseWarningKind::UnknownClef:
        return "A clef of an unknown sign is skipped";
    case ParseWarningKind::UnknownStaffNotation:
        return "A staff with an unknown notation is drawn as a standard staff";
    case ParseWarningKind::OtherTransposition:
        return "A transposition that is not by octaves is skipped, so the part is written in concert pitch";
    case ParseWarningKind::LaterStringConfigs:
        return "Tunings after the start of the piece are skipped";
    }
    throw std::logic_error("Unknown ParseWarningKind");
}

std::string parseWarningPlace(const ParseWarning &warning)
{
    std::vector<std::string> parts;
    if (warning.part) {
        parts.push_back(std::format("part {}", warning.part));
    }
    if (warning.measure) {
        parts.push_back(std::format("measure {}", warning.measure));
    }
    return util::join(parts, ", ");
}
