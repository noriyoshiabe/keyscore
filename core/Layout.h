#pragma once

#include "Document.h"
#include "DrawContext.h"
#include "LayoutContext.h"
#include "MusicFont.h"
#include "Type.h"
#include "Util.h"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class Layout;

enum class AlignmentType : int {
    ClefEvent,
    Barline,
    TimeSignature,
    NoteEvent,
};

using AlignmentKey = std::pair<Fraction, AlignmentType>;

struct Margin {
    float left = 0.0;
    float right = 0.0;
};

struct Spring {
    float left = 0.0;
    float right = 0.0;
};

struct Alignment {
    Fraction time;
    AlignmentType type;
    float x = 0;
    float width = 0;
    std::vector<std::weak_ptr<const Layout>> layouts;
    Margin margin;
    Spring spring;

    inline AlignmentKey key()
    {
        return AlignmentKey(time, type);
    }
};

class Layout : public util::typecast, public std::enable_shared_from_this<Layout> {
public:
    virtual ~Layout() = default;

    std::shared_ptr<LayoutContext> ctx;

    std::weak_ptr<Layout> parent;
    std::vector<std::shared_ptr<Layout>> children;

    std::shared_ptr<Alignment> alignment;
    BBox bBox;

    virtual std::string name() const;
    virtual std::string attributes() const;
    std::string description() const;

    // Draws relative to the left of the bounding box, baseline() above its bottom.
    virtual void draw(DrawContext &dc) const {}
    virtual float baseline() const { return -bBox.SW.y; }

    template <typename T>
    constexpr std::shared_ptr<T> findAncestor() const noexcept
    {
        auto p = parent.lock();
        while (p) {
            if (p->is<T>())
                return std::static_pointer_cast<T>(p);
            p = p->parent.lock();
        }
        return nullptr;
    }
};

// A layout of one element of a staff, such as a clef or a note event.
// The elements of a staff are aligned in columns shared by all staves of the measure.
class ElementLayout : public Layout {
public:
    virtual ID modelID() const = 0;
    virtual AlignmentKey alignmentKey() const = 0;
    virtual Margin margin() const { return {}; }
    virtual Spring spring() const { return {}; }

    // Sets bBox as if the element were at x = 0.
    // LayoutAligner moves it to its column afterwards.
    virtual void measure() = 0;

    void draw(DrawContext &dc) const override = 0;
};

class MeasureLayout : public Layout {
public:
    int measureNumber;
    std::map<AlignmentKey, std::shared_ptr<Alignment>> alignments;

    std::string name() const override;

    float width() const;
};

class StaffLayout : public Layout {
public:
    int partIndex;
    int staffIndex;

    std::string name() const override;

    void draw(DrawContext &dc) const override;
};

class TimeSignatureLayout : public ElementLayout {
public:
    TimeSignatureLayout(const Glyph &glyphCount, const Glyph &glyphUnit)
        : glyphCount(glyphCount), glyphUnit(glyphUnit) {}

    const Glyph &glyphCount;
    const Glyph &glyphUnit;

    std::shared_ptr<const TimeSignature> timeSignature;

    std::string name() const override;

    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    Margin margin() const override;

    void measure() override;
    void draw(DrawContext &dc) const override;
};

class BarlineLayout : public ElementLayout {
public:
    std::shared_ptr<const Barline> barline;

    std::string name() const override;

    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    Margin margin() const override;

    void measure() override;
    void draw(DrawContext &dc) const override;
};

class ClefEventLayout : public ElementLayout {
public:
    ClefEventLayout(const Glyph &glyph)
        : glyph(glyph) {}
    const Glyph &glyph;

    std::shared_ptr<const ClefEvent> clefEvent;

    std::string name() const override;

    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    Margin margin() const override;

    void measure() override;
    void draw(DrawContext &dc) const override;
};

class NoteEventLayout : public ElementLayout {
public:
    int voiceIndex;
    std::shared_ptr<const NoteEvent> noteEvent;
    Fraction time;
    NoteValue duration;
    bool tiedToNext = false;

    std::string name() const override;

    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    Margin margin() const override;
    Spring spring() const override;

    void measure() override;
    void draw(DrawContext &dc) const override;
};

class RestLayout : public ElementLayout {
public:
    RestLayout(const Glyph &glyph)
        : glyph(glyph) {}
    const Glyph &glyph;

    ID id;
    Fraction time;
    NoteValue duration;

    std::string name() const override;

    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    Margin margin() const override;
    Spring spring() const override;

    void measure() override;
    void draw(DrawContext &dc) const override;
    float baseline() const override;

private:
    float y() const;
};

class NoteLayout : public ElementLayout {
public:
    NoteLayout(const Glyph &glyph)
        : glyph(glyph) {}
    const Glyph &glyph;

    std::shared_ptr<const Note> note;
    int staffPosition;
    // The next note of a tie, from the origin of this note's glyph. Empty when the note is not tied to the next one.
    std::optional<Point> tieEnd;

    std::string name() const override;

    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    void measure() override;
    void draw(DrawContext &dc) const override;
    float baseline() const override;

private:
    const NoteValue &duration() const;
    void drawTie(DrawContext &dc) const;
};
