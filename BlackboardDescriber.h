#pragma once

#include "Blackboard.h"
#include "Describer.h"

class BlackboardDescriber : public Describer {
public:
    static std::string describe(const Blackboard &blackboard);

private:
    void visit(const Blackboard &blackboard);
    void visit(const TimeSlot &timeSlot);
    void visit(const Element &element);
    void visit(const EventRef &event);
    void visit(const ClefEvent *clefEvent);
    void visit(const NoteEvent *noteEvent);
    void visit(const NoteValue &noteValue);
    void visit(const Note &note);
    void visit(const Pitch &pitch);
};

