#include "Document.h"
#include "Util.h"

#include <variant>

std::string Document::toString() const
{
    std::string result;
    int indent = 0;

    result =+ "__root__:\n";
    indent += 2;

    result += std::format("{:{}}global:\n", "", indent);
    indent += 2;

    result += std::format("{:{}}measures:\n", "", indent);
    indent += 2;

    for (auto measureGlobal : global.measures) {
        result += std::format("{:{}}-\n", "", indent);
        indent += 2;

        if (measureGlobal.barline) {
            result += std::format("{:{}}barline:\n", "", indent);
            indent += 2;
            result += std::format("{:{}}type: {}\n", "", indent, measureGlobal.barline.value().type);
            indent -= 2;
        }

        if (measureGlobal.time) {
            result += std::format("{:{}}time:\n", "", indent);
            indent += 2;
            result += std::format("{:{}}count: {}\n", "", indent, measureGlobal.time.value().count);
            result += std::format("{:{}}unit: {}\n", "", indent, measureGlobal.time.value().unit);
            indent -= 2;
        }

        indent -= 2;
    }

    indent -= 2;

    result += std::format("{:{}}parts:\n", "", indent);
    indent += 2;

    for (auto part : parts) {
        result += std::format("{:{}}-\n", "", indent);
        indent += 2;
        result += std::format("{:{}}measures:\n", "", indent);
        indent += 2;

        for (auto partMeasure : part.measures) {
            if (partMeasure.clefs) {
                result += std::format("{:{}}clefs:\n", "", indent);
                indent += 2;

                for (auto positionedClef : partMeasure.clefs.value()) {
                    result += std::format("{:{}}-\n", "", indent);
                    indent += 2;
                    result += std::format("{:{}}clef:\n", "", indent);
                    indent += 2;
                    result += std::format("{:{}}sign: {}\n", "", indent, positionedClef.clef.sign);
                    result += std::format("{:{}}staffPosition: {}\n", "", indent, positionedClef.clef.staffPosition);
                    indent -= 2;
                    indent -= 2;
                }

                indent -= 2;
            }

            result += std::format("{:{}}sequences:\n", "", indent);
            indent += 2;

            for (auto sequence : partMeasure.sequences) {
                result += std::format("{:{}}-\n", "", indent);
                indent += 2;
                result += std::format("{:{}}content:\n", "", indent);

                indent += 2;
                result += std::format("{:{}}-\n", "", indent);

                indent += 2;

                for (auto sequenceContent : sequence.content) {
                    std::visit(util::overloaded {
                        [&](Event &event) {
                            result += std::format("{:{}}duration:\n", "", indent);
                            indent += 2;

                            result += std::format("{:{}}base: {}\n", "", indent, event.duration.base);
                            if (event.duration.dots) {
                                result += std::format("{:{}}dots: {}\n", "", indent, event.duration.dots.value());
                            }

                            indent -= 2;

                            if (event.notes) {
                                result += std::format("{:{}}notes:\n", "", indent);

                                indent += 2;
                                result += std::format("{:{}}-\n", "", indent);

                                indent += 2;

                                for (auto note : event.notes.value()) {
                                    result += std::format("{:{}}pitch:\n", "", indent);
                                    indent += 2;

                                    if (note.pitch.alter) {
                                        result += std::format("{:{}}alter: {}\n", "", indent, note.pitch.alter.value());
                                    }

                                    result += std::format("{:{}}octave: {}\n", "", indent, note.pitch.octave);
                                    result += std::format("{:{}}step: {}\n", "", indent, note.pitch.step);
                                }

                                indent -= 2;
                                indent -= 2;
                            }
                        },
                    }, sequenceContent);
                }

                indent -= 2;
                indent -= 2;
                indent -= 2;
            }

            indent -= 2;
        }

        indent -= 2;
        indent += 2;
    }

    indent -= 2;

    return result;
}

std::string_view toString(BarlineType e)
{
#define CASE(v) case BarlineType::v: return #v
    switch (e) {
    CASE(regular);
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
    CASE(_1024th);
    CASE(_128th);
    CASE(_16th);
    CASE(_2048th);
    CASE(_256th);
    CASE(_32nd);
    CASE(_4096th);
    CASE(_512th);
    CASE(_64th);
    CASE(breve);
    CASE(duplexMaxima);
    CASE(eighth);
    CASE(half);
    CASE(longa);
    CASE(maxima);
    CASE(quarter);
    CASE(whole);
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
