#pragma once

#include "LayoutContext.h"

class MeasureLayout;
class TimeSignatureLayout;
class BarlineLayout;
class StaffLayout;
class ClefEventLayout;
class NoteEventLayout;
class NoteLayout;

class Layout {
public:
    class Visitor {
    public:
        virtual ~Visitor() = default;
        virtual void visit(MeasureLayout &layout) = 0;
        virtual void visit(TimeSignatureLayout &layout) = 0;
        virtual void visit(BarlineLayout &layout) = 0;
        virtual void visit(StaffLayout &layout) = 0;
        virtual void visit(ClefEventLayout &layout) = 0;
        virtual void visit(NoteEventLayout &layout) = 0;
        virtual void visit(NoteLayout &layout) = 0;
    };

    virtual ~Layout() = default;

    std::shared_ptr<LayoutContext> ctx;

    std::weak_ptr<Layout> parent;
    std::vector<std::shared_ptr<Layout>> children;

    virtual void accept(Visitor &visitor);

    virtual std::string name() const;
    virtual std::string attributes() const;
    std::string description() const;
};

class MeasureLayout : public Layout {
public:
    int measureNumber;

    void accept(Visitor &visitor) override;
    std::string name() const override;
};

class TimeSignatureLayout : public Layout {
public:
    const TimeSignature *timeSignature;

    void accept(Visitor &visitor) override;
    std::string name() const override;
};

class BarlineLayout : public Layout {
public:
    const Barline *barline;

    void accept(Visitor &visitor) override;
    std::string name() const override;
};

class StaffLayout : public Layout {
public:
    int partIndex;
    int staffIndex;

    void accept(Visitor &visitor) override;
    std::string name() const override;
};

class ClefEventLayout : public Layout {
public:
    const ClefEvent *clefEvent;

    void accept(Visitor &visitor) override;
    std::string name() const override;
};

class NoteEventLayout : public Layout {
public:
    int voiceIndex;
    const NoteEvent *noteEvent;

    void accept(Visitor &visitor) override;
    std::string name() const override;
};

class NoteLayout : public Layout {
public:
    const Note *note;

    void accept(Visitor &visitor) override;
    std::string name() const override;
};
