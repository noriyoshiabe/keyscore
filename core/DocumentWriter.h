#pragma once

#include "Document.h"
#include "MNX.h"
#include "RhythmSpelling.h"
#include "Type.h"

#include <expected>
#include <map>
#include <string>
#include <utility>
#include <vector>

// Converts a `Document` to `MNX`, the reverse of `DocumentParser`.
// Each voice is written in measures as `spellVoice` gives it, so the file shows what the layout draws.
// See docs/decisions/0032-mnx-writer.md.
class DocumentWriter {
public:
    static std::expected<MNX, std::string> write(const Document &document);

private:
    DocumentWriter(const Document &document)
        : document(document) {}

    const Document &document;
    int measureCount;
    // That of the part being written.
    int octaveTransposition = 0;

    // The MNX IDs of the written events and notes that a slur or a tie ends on, by the piece they are written in.
    // A reference always points forward, so an ID is made when it is first referred to, and is found when its piece is written.
    std::map<std::pair<const NoteEvent *, Fraction>, std::string> eventIDs;
    std::map<std::pair<const Note *, Fraction>, std::string> noteIDs;

    // The times of the pieces of each note event of the voice being written, to find the next piece and the last one.
    std::map<const NoteEvent *, std::vector<Fraction>> pieceTimes;

    MNX::GlobalData writeGlobal();
    std::expected<MNX::Part, std::string> writePart(const Part &part);
    std::expected<MNX::Sequence, std::string> writeSequence(const Voice &voice, const std::vector<SpelledPiece> &pieces, Fraction measureStart, Fraction measureEnd);
    MNX::Event writeEvent(const Voice &voice, const SpelledPiece &piece);
    std::string eventID(const NoteEvent &noteEvent, Fraction pieceTime);
    std::string noteID(const Note &note, Fraction pieceTime);
};
