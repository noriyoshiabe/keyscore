#pragma once

#include "View.h"
#include "ViewContext.h"

class ObjectView : public View {
public:
    std::shared_ptr<ViewContext> vc;
};

class StaffView : public ObjectView {
public:
    std::string name() const override;
};

class ClefEventView : public ObjectView {
public:
    const ClefEvent *ref;
    std::string name() const override;
};

class TimeSignatureView : public ObjectView {
public:
    const TimeSignature *ref;
    std::string name() const override;
};

class MeasureView : public ObjectView {
public:
    std::string name() const override;
};

class NoteEventView : public ObjectView {
public:
    const NoteEvent *ref;
    std::string name() const override;
};

