#pragma once

#include "Document.h"
#include "MNX.h"
#include "Type.h"

#include <cstddef>
#include <expected>
#include <memory>
#include <string>

class DocumentParser {
public:
    static std::expected<Document, std::string> parseFromFile(const std::string &filepath, const std::string &schemaPath);

private:
    DocumentParser(const MNX &mnx)
        : mnx(mnx) {}

    const MNX &mnx;
    Document document;

    int currentMeasure;
    std::shared_ptr<Staff> currentStaff;
    std::shared_ptr<Voice> currentVoice;
    std::shared_ptr<NoteEvent> currentNoteEvent;
    Fraction currentTime;
    Fraction currentTimeOnMeasure;

    std::expected<Document, std::string> parse();
    std::expected<void, std::string> parseGlobal();
    std::expected<void, std::string> parseMeasureGlobal(const MNX::MeasureGlobal &mnxMeasureGlobal);
    std::expected<void, std::string> parseParts();
    std::expected<void, std::string> parsePart(const MNX::Part &mnxPart);
    std::expected<void, std::string> parsePartMeasure(const MNX::PartMeasure &mnxPartMeasure);
    std::expected<void, std::string> parsePositionedClef(const MNX::PositionedClef &mnxPositionedClef);
    std::expected<void, std::string> parseSequence(const MNX::Sequence &mnxSequence, size_t sequenceIndex);
    // Moves the time on in the sequence without adding events.
    std::expected<void, std::string> skip(const std::expected<Fraction, std::string> &duration);
    // `scale` turns the written duration into the real one, such as 2/3 in a triplet.
    std::expected<void, std::string> parseEvent(const MNX::Event &mnxEvent, Fraction scale = Fraction(1, 1));
    std::expected<void, std::string> parseTuplet(const MNX::Tuplet &mnxTuplet);
    std::expected<void, std::string> parseNote(const MNX::Note &mnxNote);
};
