#pragma once

#include "View.h"
#include "Layout.h"

class MeasureView : public View {
public:
    std::shared_ptr<const MeasureLayout> layout;

    std::string name() const override;
};

class StaffView : public View {
public:
    std::shared_ptr<const StaffLayout> layout;

    std::string name() const override;
};

class TimeSignatureView : public View {
public:
    std::shared_ptr<const TimeSignatureLayout> layout;

    std::string name() const override;
};

class BarlineView : public View {
public:
    std::shared_ptr<const BarlineLayout> layout;

    std::string name() const override;
};

class ClefEventView : public View {
public:
    std::shared_ptr<const ClefEventLayout> layout;

    std::string name() const override;
};

class NoteEventView : public View {
public:
    std::shared_ptr<const NoteEventLayout> layout;

    std::string name() const override;
};

class NoteView : public View {
public:
    std::shared_ptr<const NoteLayout> layout;

    std::string name() const override;
};
