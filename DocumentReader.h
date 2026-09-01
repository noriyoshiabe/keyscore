#include "Document.h"
#include "MNX.h"

class DocumentReader {
public:
    static std::pair<Document, std::vector<std::string>> read(MNX &mnx);

private:
    void parse(MNX &mnx);
    void parse(MNX::GlobalData &mnxGlobalData);
    void parse(MNX::MeasureGlobal &mnxMeasureGlobal);
    void parse(MNX::Part &mnxPart);
    void parse(MNX::PartMeasure &mnxPartMeasure, Part &part);
    void parse(MNX::PositionedClef &mnxPositionedClef, PartMeasure &partMeasure);
    void parse(MNX::Sequence &mnxSequence, PartMeasure &partMeasure);
    void parse(MNX::Event &mnxEvent, Sequence &sequence);
    void parse(MNX::Note &mnxNote, Event &event);

    Document document;
    std::vector<std::string> errors;
};
