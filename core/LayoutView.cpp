#include "LayoutView.h"

std::string MeasureView::name() const
{
    return "MeasureView";
}

std::string StaffView::name() const
{
    return "StaffView";
}

std::string TimeSignatureView::name() const
{
    return "TimeSignatureView";
}

std::string BarlineView::name() const
{
    return "BarlineView";
}

std::string ClefEventView::name() const
{
    return "ClefEventView";
}

std::string NoteEventView::name() const
{
    return "NoteEventView";
}

std::string NoteView::name() const
{
    return "NoteView";
}
