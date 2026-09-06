#include "DocumentDescriber.h"
#include "Document.h"

std::string_view toString(BarlineType e);
std::string_view toString(ClefSign e);
std::string_view toString(NoteValueBase e);
std::string_view toString(NoteStep e);

std::string DocumentDescriber::describe(const Document &document)
{
    DocumentDescriber describer;
    describer.visit(document);
    return describer.result;
}

void DocumentDescriber::visit(const Document &document)
{
    println("global:");
    indent([&]() {
        visit(document.global);
    });
    println("parts:");
    indent([&]() {
        for (auto &part : document.parts) {
            println("- index: {}", part->index);
            indent([&]() {
                visit(*part);
            });
        }
    });
}

void DocumentDescriber::visit(const GlobalData &globalData)
{
    println("measures:");
    indent([&]() {
        for (auto &measureGlobal : globalData.measures) {
            println("- index: {}", measureGlobal->index);
            indent([&]() {
                visit(*measureGlobal);
            });
        }
    });
}

void DocumentDescriber::visit(const MeasureGlobal &measureGlobal)
{
    println("barline: {}", toString(measureGlobal.barline));
    println("time:");
    indent([&]{
        visit(measureGlobal.time);
    });
}

void DocumentDescriber::visit(const TimeSignature &timeSignature)
{
    println("count: {}", timeSignature.count);
    println("unit: {}", timeSignature.unit);
}

void DocumentDescriber::visit(const Part &part)
{
    println("measures:");
    indent([&]() {
        for (auto &partMeasure : part.measures) {
            println("- index: {}", partMeasure->index);
            indent([&]() {
                visit(*partMeasure);
            });
        }
    });
}

void DocumentDescriber::visit(const PartMeasure &partMeasure)
{
    println("clefs:");
    indent([&]() {
        for (auto &positionedClef : partMeasure.clefs) {
            println("- index: {}", positionedClef->index);
            indent([&]() {
                visit(*positionedClef);
            });
        }
    });
    println("sequences:");
    indent([&]() {
        for (auto &sequence : partMeasure.sequences) {
            println("- index: {}", sequence->index);
            indent([&]() {
                visit(*sequence);
            });
        }
    });
}

void DocumentDescriber::visit(const PositionedClef &positionedClef)
{
    println("clef:");
    indent([&]() {
        visit(positionedClef.clef);
    });
    println("position: {}", positionedClef.position);
}

void DocumentDescriber::visit(const Clef &clef)
{
    println("sign: {}", toString(clef.sign));
    println("staffPosition: {}", clef.staffPosition);
}

void DocumentDescriber::visit(const Sequence &sequence)
{
    println("content:");
    indent([&]() {
        for (auto &sequenceContent : sequence.content) {
            println("- index: {}", sequenceContent->index);
            indent([&]() {
                visit(*sequenceContent);
            });
        }
    });
}

void DocumentDescriber::visit(const SequenceContent &sequenceContent)
{
    if (const Event *event = dynamic_cast<const Event *>(&sequenceContent)) {
        visit(*event);
    }
}

void DocumentDescriber::visit(const Event &event)
{
    println("type: event");
    println("duration:");
    indent([&]() {
        visit(event.duration);
    });
    println("notes:");
    indent([&]() {
        for (auto &note : event.notes) {
            println("- index: {}", note->index);
            indent([&]() {
                visit(*note);
            });
        }
    });
}

void DocumentDescriber::visit(const NoteValue &noteValue)
{
    println("base:");
    indent([&]() {
        println("enum: {}", toString(noteValue.base));
        println("value: {}", static_cast<int>(noteValue.base));
    });
    println("dots: {}", noteValue.dots);
}

void DocumentDescriber::visit(const Note &note)
{
    println("pitch:");
    indent([&]() {
        visit(note.pitch);
    });
}

void DocumentDescriber::visit(const Pitch &pitch)
{
    println("alter: {}", pitch.alter);
    println("octave: {}", pitch.octave);
    println("step: {}", toString(pitch.step));
}

std::string_view toString(BarlineType e)
{
#define CASE(v) case BarlineType::v: return #v
    switch (e) {
    CASE(dashed);
    CASE(dotted);
    CASE(_double);
    CASE(final);
    CASE(heavy);
    CASE(heavyHeavy);
    CASE(heavyLight);
    CASE(noBarline);
    CASE(regular);
    CASE(_short);
    CASE(tick);
    }
#undef CASE
}

std::string_view toString(ClefSign e)
{
#define CASE(v) case ClefSign::v: return #v
    switch (e) {
    CASE(C);
    CASE(F);
    CASE(G);
    }
#undef CASE
}

std::string_view toString(NoteValueBase e)
{
#define CASE(v) case NoteValueBase::v: return #v
    switch (e) {
    CASE(_128th);
    CASE(_64th);
    CASE(_32nd);
    CASE(_16th);
    CASE(eighth);
    CASE(quarter);
    CASE(half);
    CASE(whole);
    CASE(breve);
    CASE(longa);
    CASE(maxima);
    CASE(duplexMaxima);
    }
#undef CASE
}

std::string_view toString(NoteStep e)
{
#define CASE(v) case NoteStep::v: return #v
    switch (e) {
    CASE(A);
    CASE(B);
    CASE(C);
    CASE(D);
    CASE(E);
    CASE(F);
    CASE(G);
    }
#undef CASE
}
