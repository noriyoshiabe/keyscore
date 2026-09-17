#include "ObjectView.h"

std::string MeasureView::name() const
{
    return "MeasureView";
}

void MeasureView::measure()
{
    View::measure();
}

std::string TimeSignatureView::name() const
{
    return "TimeSignatureView";
}

void TimeSignatureView::measure()
{
}

std::string BarlineView::name() const
{
    return "BarlineView";
}

void BarlineView::measure()
{
}

std::string StaffView::name() const
{
    return "StaffView";
}

void StaffView::measure()
{
    View::measure();
}

std::string ClefEventView::name() const
{
    return "ClefEventView";
}

void ClefEventView::measure()
{
}

std::string NoteEventView::name() const
{
    return "NoteEventView";
}

void NoteEventView::measure()
{
}

std::string NoteView::name() const
{
    return "NoteView";
}

void NoteView::measure()
{
}
