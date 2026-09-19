#include "LayoutView.h"
#include <memory>

std::string MeasureView::name() const
{
    return "MeasureView";
}

void MeasureView::measure()
{
    View::measure();
    frame.size = layoutRef->boundingRect().size;
}

void MeasureView::layout()
{
    frame.origin = layoutRef->boundingRect().origin;
    View::layout();
}

std::string StaffView::name() const
{
    return "StaffView";
}

void StaffView::measure()
{
    View::measure();
    frame.size = layoutRef->boundingRect().size;
}

void StaffView::layout()
{
    frame.origin = layoutRef->boundingRect().origin;
    View::layout();
}

std::string TimeSignatureView::name() const
{
    return "TimeSignatureView";
}

void TimeSignatureView::measure()
{
    frame.size = layoutRef->boundingRect().size;
}

void TimeSignatureView::layout()
{
    frame.origin = layoutRef->boundingRect().origin;
}

std::string BarlineView::name() const
{
    return "BarlineView";
}

void BarlineView::measure()
{
    frame.size = layoutRef->boundingRect().size;
}

void BarlineView::layout()
{
    frame.origin = layoutRef->boundingRect().origin;
}

std::string ClefEventView::name() const
{
    return "ClefEventView";
}

void ClefEventView::measure()
{
    frame.size = layoutRef->boundingRect().size;
}

void ClefEventView::layout()
{
    frame.origin = layoutRef->boundingRect().origin;
}

std::string NoteEventView::name() const
{
    return "NoteEventView";
}

void NoteEventView::measure()
{
    View::measure();
    frame.size = layoutRef->boundingRect().size;
}

void NoteEventView::layout()
{
    frame.origin = layoutRef->boundingRect().origin;
    View::layout();
}

std::string NoteView::name() const
{
    return "NoteView";
}

void NoteView::measure()
{
    frame.size = layoutRef->boundingRect().size;
}

void NoteView::layout()
{
    frame.origin = layoutRef->boundingRect().origin;
}
