#pragma once

#include <string>

// What Keyscore skipped in a file, or read as something close to it.
// The file still opens. See docs/decisions/0064-warnings-when-reading.md.
enum class ParseWarningKind {
    UnknownContent,
    GraceNotes,
    Tremolos,
    Spaces,
    KitNotes,
    ExtraVoices,
    SkippedTies,
    SkippedSlurs,
    UnknownBarline,
    UnknownClef,
    UnknownStaffNotation,
    OtherTransposition,
    LaterStringConfigs,
};

// The kind and the place, as numbers, so that the text can be written in one place, and later in other languages.
struct ParseWarning {
    ParseWarningKind kind;
    // From 1, or 0 when the warning is not in a part.
    int part = 0;
    // From 1, or 0 when the warning is about the whole part.
    int measure = 0;

    bool operator==(const ParseWarning &other) const = default;
};

// What a warning of `kind` means to the user, such as "Grace notes are skipped".
std::string parseWarningMessage(ParseWarningKind kind);
// Such as "part 1, measure 3", or "part 1".
std::string parseWarningPlace(const ParseWarning &warning);
