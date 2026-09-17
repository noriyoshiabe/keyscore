#pragma once

#include "View.h"
#include "ViewContext.h"

class ObjectView : public View {
public:
    std::shared_ptr<ViewContext> vc;
    Point offset;
};

class MeasureView : public ObjectView {
public:
    int measureNumber;

    std::string name() const override;
    void measure() override;
};

class TimeSignatureView : public ObjectView {
public:
    const TimeSignature *timeSignature;
    std::string name() const override;
    void measure() override;
};

class BarlineView : public ObjectView {
public:
    const Barline *barline;
    std::string name() const override;
    void measure() override;
};

class StaffView : public ObjectView {
public:
    int partIndex;
    int staffIndex;

    std::string name() const override;
    void measure() override;
};

class ClefEventView : public ObjectView {
public:
    const ClefEvent *clefEvent;
    std::string name() const override;
    void measure() override;
};

class NoteEventView : public ObjectView {
public:
    int voiceIndex;
    const NoteEvent *noteEvent;
    std::string name() const override;
    void measure() override;
};

class NoteView : public ObjectView {
public:
    const Note *note;
    std::string name() const override;
    void measure() override;
};
