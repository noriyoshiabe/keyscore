#include "DocumentDescriber.h"
#include "Document.h"
#include "Util.h"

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
            indent([&]() {
                visit(*part);
            });
        }
    });
}

void DocumentDescriber::visit(const GlobalData &globalData)
{
    println("timeSignatures:");
    indent([&]() {
        for (auto &[time, timeSignature] : globalData.timeSignatures) {
            println("{}:", time);
            indent([&]() {
                visit(*timeSignature);
            });
        }
    });

    println("barlines:");
    indent([&]() {
        for (auto &[time, barline] : globalData.barlines) {
            println("{}:", time);
            indent([&]() {
                visit(*barline);
            });
        }
    });
}

void DocumentDescriber::visit(const TimeSignature &timeSignature)
{
    println("time: {}", timeSignature.time);
    println("count: {}", timeSignature.count);
    println("unit: {}", timeSignature.unit);
}

void DocumentDescriber::visit(const Barline &barline)
{
    println("time: {}", barline.time);
    println("barline: {}", toString(barline.barline));
}

void DocumentDescriber::visit(const Part &part)
{
    deindent([&]() {
        println("- measureEvents:");
    });
    indent([&]() {
        for (auto &[time, measureEvent] : part.measureEvents) {
            println("{}:", time);
            indent([&]() {
                visit(*measureEvent);
            });
        }
    });
    deindent([&]() {
        println("- voices:");
    });
    indent([&]() {
        for (auto &voice : part.voices) {
            indent([&]() {
                visit(*voice);
            });
        }
    });
}

void DocumentDescriber::visit(const MeasureEvent &measureEvent)
{
    std::visit(util::overloaded {
        [&](const ClefEvent &e) {
            visit(e);
        },
    }, measureEvent);
}

void DocumentDescriber::visit(const ClefEvent &clefEvent)
{
    println("type: ClefEvent");
    println("time: {}", clefEvent.time);
    println("sign: {}", toString(clefEvent.sign));
    println("staffPosition: {}", clefEvent.staffPosition);
}


void DocumentDescriber::visit(const Voice &voice)
{
    deindent([&]() {
        println("- events:");
    });
    indent([&]() {
        for (auto &[time, voiceEvent] : voice.events) {
            println("{}:", time);
            indent([&]() {
                visit(*voiceEvent);
            });
        }
    });
}

void DocumentDescriber::visit(const VoiceEvent &voiceEvent)
{
    std::visit(util::overloaded {
        [&](const NoteEvent &e) {
            visit(e);
        },
    }, voiceEvent);
}

void DocumentDescriber::visit(const NoteEvent &noteEvent)
{
    println("type: NoteEvent");
    println("time: {}", noteEvent.time);
    println("duration:");
    indent([&]() {
        visit(noteEvent.duration);
    });
    println("notes:");
    indent([&]() {
        for (auto &note : noteEvent.notes) {
            indent([&]() {
                visit(*note);
            });
        }
    });
}

void DocumentDescriber::visit(const NoteValue &noteValue)
{
    println("time: {}", noteValue.time);
    println("base: {}", toString(noteValue.base));
    println("dots: {}", noteValue.dots);
}

void DocumentDescriber::visit(const Note &note)
{
    deindent([&]() {
        println("- pitch:");
    });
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
