#pragma once

#include "Document.h"
#include "MNX.h"
#include "ParseWarning.h"
#include "Type.h"

#include <cstddef>
#include <expected>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class DocumentParser {
public:
    // An error names the part and the measure where it is, and the warnings name theirs.
    static std::expected<ParsedDocument, std::string> parseFromFile(const std::filesystem::path &filepath);

private:
    DocumentParser(const MNX &mnx)
        : mnx(mnx) {}

    const MNX &mnx;
    Document document;

    // From 1.
    int currentMeasure;
    int currentPartNumber = 0;
    std::shared_ptr<Part> currentPart;
    std::shared_ptr<Staff> currentStaff;
    std::shared_ptr<Voice> currentVoice;
    std::shared_ptr<NoteEvent> currentNoteEvent;
    Fraction currentTime;
    Fraction currentTimeOnMeasure;

    // MNX names the notes that ties end on and the events that slurs end on by their IDs.
    // They are connected after all parts are read, because they can point forward.
    // Each keeps the place of its start, for a warning when it cannot be stored.
    struct PendingTie {
        std::shared_ptr<Note> note;
        std::string target;
        ParseWarning skipped;
    };
    struct PendingSlur {
        std::shared_ptr<NoteEvent> start;
        std::string target;
        ParseWarning skipped;
    };
    std::unordered_map<std::string, std::shared_ptr<NoteEvent>> noteEventsByID;
    std::unordered_map<std::string, std::shared_ptr<Note>> notesByID;
    std::vector<PendingTie> pendingTies;
    std::vector<PendingSlur> pendingSlurs;
    std::vector<ParseWarning> warnings;

    // A warning of `kind` at the current part and measure.
    ParseWarning warningHere(ParseWarningKind kind) const;
    void warn(ParseWarningKind kind);
    // `message` with the current part and measure before it.
    std::string placed(const std::string &message, bool inMeasure = true) const;

    std::expected<ParsedDocument, std::string> parse();
    std::expected<void, std::string> parseGlobal();
    std::expected<void, std::string> parseMeasureGlobal(const MNX::MeasureGlobal &mnxMeasureGlobal);
    std::expected<void, std::string> parseParts();
    std::expected<void, std::string> parsePart(const MNX::Part &mnxPart);
    std::expected<void, std::string> parsePartMeasure(const MNX::PartMeasure &mnxPartMeasure);
    std::expected<void, std::string> parsePositionedClef(const MNX::PositionedClef &mnxPositionedClef);
    // Sets `currentStaff` to the staff with the MNX number, from 1, or the first one.
    std::expected<void, std::string> selectStaff(std::optional<int> number);
    std::expected<void, std::string> parseSequence(const MNX::Sequence &mnxSequence, size_t voiceIndex);
    // Moves the time on in the sequence without adding events.
    std::expected<void, std::string> skip(const std::expected<Fraction, std::string> &duration);
    // `scale` turns the written duration into the real one, such as 2/3 in a triplet.
    std::expected<void, std::string> parseEvent(const MNX::Event &mnxEvent, Fraction scale = Fraction(1, 1));
    std::expected<void, std::string> parseTuplet(const MNX::Tuplet &mnxTuplet);
    std::expected<void, std::string> parseNote(const MNX::Note &mnxNote);
    // Only what Keyscore can store is kept: see Note::tied and Slur.
    void connectTiesAndSlurs();
    // Joins the note events that are tied in every note into one, as Keyscore stores them.
    // See docs/decisions/0037-tie-chains.md.
    void joinTieChains(const std::shared_ptr<Voice> &voice);
};
