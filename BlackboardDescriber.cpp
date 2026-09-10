#include "BlackboardDescriber.h"
#include "Util.h"

std::string BlackboardDescriber::describe(const Blackboard &blackboard)
{
    BlackboardDescriber describer;
    describer.visit(blackboard);
    return describer.result();
}

void BlackboardDescriber::visit(const Blackboard &blackboard)
{
    println("timeline:");
    indent([&]() {
        for (auto &[time, timeSlot] : blackboard.timeline) {
            println("{}:", time);
            indent([&]() {
                visit(timeSlot);
            });
        }
    });
}

void BlackboardDescriber::visit(const TimeSlot &timeSlot)
{
    println("time:{}", timeSlot.time);
    println("elements:");
    indent([&]() {
        for (auto &element : timeSlot.elements) {
            visit(element);
        }
    });
}

void BlackboardDescriber::visit(const Element &element)
{
    println("- element:");
    indent([&]() {
        std::visit(util::overloaded {
            [&](const ClefEvent *e) {
                println("event:");
                indent([&]() {
                    visit(e);
                });
                println("partIndex: {}", element.partIndex);
            },
            [&](const NoteEvent *e) {
                indent([&]() {
                    visit(e);
                });
                println("partIndex: {}", element.partIndex);
                println("voiceIndex: {}", element.voiceIndex);
            },
        }, element.event);

    });
}

void BlackboardDescriber::visit(const ClefEvent *clefEvent)
{
    println("type: ClefEvent");
    println("time: {}", clefEvent->time);
    println("sign: {}", toString(clefEvent->sign));
    println("staffPosition: {}", clefEvent->staffPosition);
}

void BlackboardDescriber::visit(const NoteEvent *noteEvent)
{
    println("type: NoteEvent");
    println("time: {}", noteEvent->time);
    println("duration:");
    indent([&]() {
        visit(noteEvent->duration);
    });
    println("notes:");
    indent([&]() {
        for (auto &note : noteEvent->notes) {
            indent([&]() {
                visit(*note);
            });
        }
    });
}

void BlackboardDescriber::visit(const NoteValue &noteValue)
{
    println("time: {}", noteValue.time);
    println("base: {}", toString(noteValue.base));
    println("dots: {}", noteValue.dots);
}

void BlackboardDescriber::visit(const Note &note)
{
    deindent([&]() {
        println("- pitch:");
    });
    indent([&]() {
        visit(note.pitch);
    });
}

void BlackboardDescriber::visit(const Pitch &pitch)
{
    println("alter: {}", pitch.alter);
    println("octave: {}", pitch.octave);
    println("step: {}", toString(pitch.step));
}
