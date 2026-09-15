#pragma once

#include "View.h"
#include "ViewContext.h"

class ObjectView : public View {
public:
    std::shared_ptr<ViewContext> vc;
    Point offset;
};

class StaffView : public ObjectView {
public:
    std::string name() const override;
    void measure() override;
};

class ClefEventView : public ObjectView {
public:
    const ClefEvent *ref;
    std::string name() const override;
    void measure() override;
};

class TimeSignatureView : public ObjectView {
public:
    const TimeSignature *ref;
    std::string name() const override;
    void measure() override;
};

class MeasureView : public ObjectView {
public:
    std::string name() const override;
    void measure() override;
};

class NoteEventView : public ObjectView {
public:
    const NoteEvent *ref;
    std::string name() const override;
    void measure() override;
};
