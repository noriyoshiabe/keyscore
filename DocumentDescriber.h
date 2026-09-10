#pragma once

#include "Document.h"
#include "Describer.h"

class DocumentDescriber : public Describer {
public:
    static std::string describe(const Document &document);

private:
    void visit(const Document &document);
    void visit(const GlobalData &globalData);
    void visit(const TimeSignature &timeSignature);
    void visit(const Barline &barline);
    void visit(const Part &part);
    void visit(const MeasureEvent &measureEvent);
    void visit(const ClefEvent &clefEvent);
    void visit(const Voice &voice);
    void visit(const VoiceEvent &voiceEvent);
    void visit(const NoteEvent &noteEvent);
    void visit(const NoteValue &noteValue);
    void visit(const Note &note);
    void visit(const Pitch &pitch);
};
