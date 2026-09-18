#pragma once

#include "LayoutContext.h"

class Layout {
public:
    virtual ~Layout() = default;

    std::shared_ptr<LayoutContext> ctx;

    std::weak_ptr<Layout> parent;
    std::vector<std::shared_ptr<Layout>> children;

    virtual std::string name() const;
    virtual std::string attributes() const;
    std::string description() const;
};

class MeasureLayout : public Layout {
public:
    int measureNumber;

    std::string name() const override;
};

class TimeSignatureLayout : public Layout {
public:
    const TimeSignature *timeSignature;
    std::string name() const override;
};

class BarlineLayout : public Layout {
public:
    const Barline *barline;
    std::string name() const override;
};

class StaffLayout : public Layout {
public:
    int partIndex;
    int staffIndex;

    std::string name() const override;
};

class ClefEventLayout : public Layout {
public:
    const ClefEvent *clefEvent;
    std::string name() const override;
};

class NoteEventLayout : public Layout {
public:
    int voiceIndex;
    const NoteEvent *noteEvent;
    std::string name() const override;
};

class NoteLayout : public Layout {
public:
    const Note *note;
    std::string name() const override;
};
