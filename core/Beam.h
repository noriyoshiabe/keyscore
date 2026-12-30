#pragma once

#include "DrawContext.h"
#include "LayoutContext.h"

#include <memory>
#include <vector>

class StemmedLayout;

// The beams that join the stems of two or more note events on a row of a staff, in the coordinates of the staff.
// See docs/decisions/0071-place-beams-after-the-columns.md.
class Beam {
public:
    // The note events in order of time. Each is joined to the next one.
    Beam(std::shared_ptr<LayoutContext> ctx, std::vector<std::shared_ptr<StemmedLayout>> noteEvents);

    // All stems go the same way.
    bool stemUp() const;

    // Sets the height and the slant from where the note events stand now.
    // It must be called again whenever their columns move.
    void place();
    // The y of the outer edge, where the stems end, after place().
    float yAt(float x) const;

    void draw(DrawContext &dc) const;

    std::vector<std::shared_ptr<StemmedLayout>> noteEvents;

private:
    std::shared_ptr<LayoutContext> ctx;
    float left = 0;
    float leftY = 0;
    // How much y grows for each staff space to the right.
    float slope = 0;

    void drawLine(DrawContext &dc, int level, float from, float to) const;
};
