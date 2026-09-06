#pragma once

#include "Document.h"
#include "MNX.h"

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

