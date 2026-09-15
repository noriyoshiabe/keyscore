#include "ObjectView.h"

std::string StaffView::name() const
{
    return "StaffView";
}

std::string ClefEventView::name() const
{
    return "ClefEventView";
}

std::string TimeSignatureView::name() const
{
    return "TimeSignatureView";
}

std::string MeasureView::name() const
{
    return "MeasureView";
}

std::string NoteEventView::name() const
{
    return "NoteEventView";
}
