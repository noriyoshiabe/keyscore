#include "LayoutView.h"
#include <memory>

std::string MeasureView::name() const
{
    return "MeasureView";
}

void MeasureView::measure()
{
    View::measure();

    frame.size = layout->boundingRect().size;
}

std::string StaffView::name() const
{
    return "StaffView";
}

void StaffView::measure()
{
    View::measure();

    frame.size = layout->boundingRect().size;
}

std::string TimeSignatureView::name() const
{
    return "TimeSignatureView";
}

void TimeSignatureView::measure()
{
    frame.size = layout->boundingRect().size;
}

std::string BarlineView::name() const
{
    return "BarlineView";
}

void BarlineView::measure()
{
    frame.size = layout->boundingRect().size;
}

std::string ClefEventView::name() const
{
    return "ClefEventView";
}

void ClefEventView::measure()
{
    frame.size = layout->boundingRect().size;
}

std::string NoteEventView::name() const
{
    return "NoteEventView";
}

void NoteEventView::measure()
{
    View::measure();

    frame.size = layout->boundingRect().size;
}

std::string NoteView::name() const
{
    return "NoteView";
}

void NoteView::measure()
{
    frame.size = layout->boundingRect().size;
}
