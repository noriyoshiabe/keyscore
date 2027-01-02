#pragma once

#include "Document.h"
#include "DrawContext.h"
#include "LayoutContext.h"
#include "MusicFont.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class Beam;
class Layout;

enum class AlignmentType : int {
    ClefEvent,
    Barline,
    KeySignature,
    TimeSignature,
    NoteEvent,
};

using AlignmentKey = std::pair<Fraction, AlignmentType>;

struct Margin {
    float left = 0.0;
    float right = 0.0;
};

struct Alignment {
    Fraction time;
    AlignmentType type;
    float x = 0;
    // The whole width of the column, `leading` included.
    float width = 0;
    // The width left of the origins of the elements, which the column aligns.
    float leading = 0;
    std::vector<std::weak_ptr<const Layout>> layouts;
    Margin margin;
    // The distance from the origin of the column to that of the next one in a line that is not stretched, and zero if nothing stretches.
    float distance = 0;
    // The part of the distance that the elements and the margins fill, which does not stretch.
    float occupied = 0;

    // The free space after the right margin when the distances of the line are multiplied by `factor`.
    float spaceAfter(float factor) const { return std::max(0.0f, distance * factor - occupied); }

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
    // A container, such as a measure or a staff, is at `position` in its parent, and its bBox is in its own coordinates.
    // An element leaves `position` at zero, and its bBox is in the coordinates of its parent.
    Point position;
    BBox bBox;

    virtual std::string name() const;
    virtual std::string attributes() const;
    std::string description() const;

    // Draws relative to the left of the bounding box, baseline() above its bottom.
    // An element draws leftBearing() right of that left, so that accidentals can stand left of its origin.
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
// Their times are from the start of the measure, so a measure layout does not depend on where the measure is.
class ElementLayout : public Layout {
public:
    virtual ID modelID() const = 0;
    virtual AlignmentKey alignmentKey() const = 0;
    virtual Margin margin() const { return {}; }
    // How long a note event or a rest lasts, which sets the space after its column, and zero for other elements.
    virtual Fraction length() const { return Fraction::zero(); }
    // The width of what stands left of the origin, such as accidentals.
    // The column aligns the origins of its elements, so noteheads line up with or without accidentals.
    virtual float leftBearing() const { return 0; }

    // Sets bBox as if the origin were at x = 0.
    // LayoutAligner moves it to its column afterwards.
    virtual void measure() = 0;

    void draw(DrawContext &dc) const override = 0;

    // Where draw() has its origin, in the coordinates of the parent.
    Point origin() const;
};

// The ends of a tie or a slur, in the coordinates of its system, and the side it bows to.
struct Curve {
    Point start;
    Point end;
    bool above = false;
};

// The bracket and the number of a tuplet, or a part of them over a line break, in the coordinates of its system.
struct TupletBracket {
    float left;
    float right;
    // The line of the bracket, which the number is centered on.
    float y;
    // 0 for the part after a line break, which shows no number.
    int number;
    // A part of a bracket over a line break has no hook at the break.
    bool leftHook;
    bool rightHook;
    // A tuplet with a beam of its own shows only its number, in the middle between left and right.
    bool numberOnly = false;
};

// What joins the rows of a part at the start of a system.
// See docs/decisions/0077-start-of-a-system.md.
enum class PartSymbol {
    None,
    // For a five-line staff with its tab staff.
    Bracket,
    // For the staves of a keyboard.
    Brace,
};

// What stands left of the rows of a part in a system.
struct PartStart {
    // Empty when no name is shown.
    std::string name{};
    PartSymbol symbol = PartSymbol::None;
    // The top line of the first row and the bottom line of the last, in the coordinates of the system.
    float top = 0;
    float bottom = 0;
};

// A page, with its bBox from the origin to its size.
class PageLayout : public Layout {
public:
    std::string name() const override;
};

// One line of the score.
class SystemLayout : public Layout {
public:
    std::vector<Curve> ties;
    std::vector<Curve> slurs;
    std::vector<TupletBracket> tuplets;
    // The parts in score order.
    std::vector<PartStart> partStarts;
    // The space left of the staves for the part starts.
    float indent = 0;

    std::string name() const override;

    void drawSlur(DrawContext &dc, const Curve &slur) const;
    void drawTuplet(DrawContext &dc, const TupletBracket &tuplet) const;
    // The digits of the number side by side, or an empty size without a number.
    Size tupletNumberSize(int number) const;

    // Multiplies the distances between the columns of all measures by one factor, so that the system becomes `width` wide with its indent.
    // A system that is too wide shrinks, down to no free space at all.
    void justify(float width);
    // Places the header, the measures and the courtesy key signature side by side after the indent, and fits bBox around them.
    void arrange();
    // Grows bBox over the ties, the slurs and the tuplet brackets, which the connectors add after arrange.
    void fitConnections();
    // The top line of the first staff and the bottom line of the last, in the coordinates of the system.
    float topLine() const;
    float bottomLine() const;
    // Where the header ends and where the last measure ends, before a courtesy key signature.
    float headerRight() const;
    float right() const;
    void draw(DrawContext &dc) const override;

    // The space that the part starts take left of the staves.
    static float indentFor(LayoutContext &ctx, const std::vector<PartStart> &partStarts);

private:
    void drawPartStart(DrawContext &dc, const PartStart &partStart) const;
};

// A layout whose staves share columns of elements: a measure or a system header.
class ColumnsLayout : public Layout {
public:
    std::map<AlignmentKey, std::shared_ptr<Alignment>> alignments;
    // What the distances between the columns are multiplied by. 1 is a line that is not stretched.
    float distanceFactor = 1;

    virtual float width() const;
    // The width with the distances multiplied by `factor`, whatever distanceFactor is now.
    float widthAt(float factor) const;

    // Places the columns with the distances multiplied by `factor`, moves the elements with them, and sizes the staves and itself.
    // It can be called again with another factor.
    void placeColumns(float factor);

private:
    void centerInMeasure(Layout &element) const;
};

class MeasureLayout : public ColumnsLayout {
public:
    int measureNumber;

    std::string name() const override;
    // Draws the barlines between the rows of a part. The rows draw their own.
    void draw(DrawContext &dc) const override;
};

// The clef and the key signature of each staff at the start of a system.
class SystemHeaderLayout : public ColumnsLayout {
public:
    std::string name() const override;

    float width() const override;
};

// The courtesy key signature of each staff at the end of a system, before a line that starts with a key change.
class SystemCourtesyLayout : public ColumnsLayout {
public:
    std::string name() const override;

    float width() const override;
};

// One row of a staff: the five-line staff or the tab staff.
class StaffLayout : public Layout {
public:
    int partIndex;
    int staffIndex;
    StaffRow row = StaffRow::Standard;
    // 0 for the first row of the staff, and 1 for the tab staff under a five-line staff.
    int rowIndex = 0;
    // The strings of the tuning, one line each on a tab staff.
    int stringCount = 0;
    std::vector<std::shared_ptr<Beam>> beams;

    std::string name() const override;
    std::string attributes() const override;

    // The y of the top line, the bottom line, and the middle between them.
    float topLine() const;
    float bottomLine() const;
    float middle() const;

    void draw(DrawContext &dc) const override;
    // The line of `string` on a tab staff, with the gaps around the frets, in the pen of `dc`.
    void drawString(DrawContext &dc, int string) const;

    // Places the beams where the columns stand now, and makes the stems reach them.
    void placeBeams();

private:
    // The ranges of x on the line of each string that the frets cut out, by string.
    std::map<int, std::vector<std::pair<float, float>>> fretGaps() const;
};

class TimeSignatureLayout : public ElementLayout {
public:
    // The digits of the count and the unit, from left to right.
    std::vector<const Glyph *> countDigits;
    std::vector<const Glyph *> unitDigits;

    std::shared_ptr<const TimeSignature> timeSignature;

    std::string name() const override;

    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    Margin margin() const override;

    void measure() override;
    void draw(DrawContext &dc) const override;

private:
    struct PlacedDigit {
        const Glyph *glyph;
        Point origin;
    };

    std::vector<PlacedDigit> placedDigits() const;
};

class BarlineLayout : public ElementLayout {
public:
    std::shared_ptr<const Barline> barline;
    // The end of the measure that the barline closes.
    Fraction time;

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

    // ID::zero() for the treble clef that a staff without clefs is drawn with.
    ID id;
    // From the start of the measure. A clef in a system header is at zero.
    Fraction time;
    int staffPosition;

    std::string name() const override;

    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    Margin margin() const override;
    float leftBearing() const override;

    void measure() override;
    void draw(DrawContext &dc) const override;
    float baseline() const override;
};

class KeySignatureLayout : public ElementLayout {
public:
    KeySignatureLayout(const Glyph &glyph)
        : glyph(glyph) {}
    // The sharp or the flat.
    const Glyph &glyph;

    ID id;
    Fraction time;
    // The staff position of each natural that cancels the old key, from left to right. They stand before the accidentals.
    std::vector<int> naturalStaffPositions;
    // The staff position of each accidental, from left to right.
    std::vector<int> staffPositions;

    std::string name() const override;

    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    Margin margin() const override;

    void measure() override;
    void draw(DrawContext &dc) const override;

private:
    struct Sign {
        const Glyph &glyph;
        Point origin;
    };

    // The naturals and then the accidentals, with their origins.
    std::vector<Sign> signs() const;
};

// A note event on a row of a staff: one stem for all of its notes, with a flag, or with a beam to other note events.
// The subclasses give the notes on their rows, the noteheads or the frets, and where the stem stands on them.
class StemmedLayout : public ElementLayout {
public:
    static constexpr float StemLength = 3.5;

    int voiceIndex;
    std::shared_ptr<const NoteEvent> noteEvent;
    Fraction time;
    NoteValue duration;
    // Whether another voice of the staff is drawn in the measure.
    bool multipleVoices = false;
    // See NotePlan.
    int beamsToNext = 0;
    bool hookForward = false;
    // The beam that joins it to its neighbors, which its staff owns. Without one it has a flag.
    std::weak_ptr<const Beam> beam;

    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    Margin margin() const override;
    Fraction length() const override;

    void measure() override;
    void draw(DrawContext &dc) const override;

    // See docs/decisions/0030-stem-directions.md.
    bool stemUp() const;
    // The ends of the stem, the flag and the notes, in the coordinates of its staff.
    float top() const;
    float bottom() const;
    // The x of the stem, and the y of the middle of the staff, in the coordinates of its staff.
    float stemPosition() const;
    float middleY() const;
    // The y of the highest and the lowest note, in the coordinates of the staff.
    virtual float highestY() const = 0;
    virtual float lowestY() const = 0;

    // Ends the stem at `y`, where its beam is, and measures again where the note event stands.
    void fitStem(float y);

protected:
    // Measures the notes, and gives their box.
    virtual BBox measureNotes() = 0;
    // Where the stem stands, from the origin, and where it starts, in the coordinates of the staff.
    virtual float stemX() const = 0;
    virtual float stemStart() const = 0;

private:
    // Where the beam ends the stem, once it is placed.
    std::optional<float> beamY;

    bool hasStem() const;
    // The y where the stem ends, before a flag lengthens it.
    float stemEnd() const;
    std::optional<LayoutContext::Flag> flag() const;
};

class NoteEventLayout : public StemmedLayout {
public:
    bool tiedToNext = false;

    std::string name() const override;

    float leftBearing() const override;

    // Whether ties and slurs go above the notes.
    bool curvesAbove() const;
    // Where a slur above or below meets this note event, in the coordinates of its staff.
    Point slurPoint(bool above) const;
    float highestY() const override;
    float lowestY() const override;

protected:
    BBox measureNotes() override;
    float stemX() const override;
    float stemStart() const override;

private:
    Point stemAnchor() const;
    int highestStaffPosition() const;
    int lowestStaffPosition() const;
    void placeAccidentals();
};

// The tab clef at the start of a tab staff, in a system header.
class TabClefLayout : public ElementLayout {
public:
    TabClefLayout(const Glyph &glyph)
        : glyph(glyph) {}
    const Glyph &glyph;

    std::string name() const override;

    // The clef comes from the tuning, which has no ID of its own.
    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    Margin margin() const override;
    float leftBearing() const override;

    void measure() override;
    void draw(DrawContext &dc) const override;
    float baseline() const override;

private:
    float y() const;
};

// A note event on a tab staff: the frets of its notes that have a tab position, and its rhythm.
// It shares the column of the note event on the five-line staff above.
// See docs/decisions/0055-stems-on-the-frets.md.
class TabNoteEventLayout : public StemmedLayout {
public:
    std::string name() const override;

    float leftBearing() const override;

    // The x of the middle of the notehead that the five-line staff draws, from the origin.
    // The frets and the stem stand on it.
    float centerX() const;
    // A half note and longer draw their frets in circles.
    bool circlesFrets() const;
    float highestY() const override;
    float lowestY() const override;

protected:
    BBox measureNotes() override;
    float stemX() const override;
    float stemStart() const override;
};

// The fret of a note on the line of its string, centered under the notehead that the five-line staff draws.
// It is in a circle for a half note and longer, and the dots of the note event follow it.
class FretLayout : public ElementLayout {
public:
    std::shared_ptr<const Note> note;
    int string;
    std::vector<const Glyph *> digits;

    std::string name() const override;

    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    float leftBearing() const override;
    void measure() override;
    void draw(DrawContext &dc) const override;
    float baseline() const override;

private:
    struct PlacedDigit {
        const Glyph *glyph;
        Point origin;
    };

    struct Circle {
        Point center;
        float radiusX;
        float radiusY;
    };

    const TabNoteEventLayout &noteEvent() const;
    // The digits with their origins, from the origin of the fret on the line of its string.
    std::vector<PlacedDigit> placedDigits() const;
    // The box of the digits around that origin.
    BBox digitsBox() const;
    std::optional<Circle> circle() const;
    // The box of the digits, the circle and the dots around that origin.
    BBox box() const;
};

class RestLayout : public ElementLayout {
public:
    RestLayout(const Glyph &glyph)
        : glyph(glyph) {}
    const Glyph &glyph;

    int voiceIndex;
    Fraction time;
    NoteValue duration;
    // A whole rest for an empty measure, which stands in the middle of the measure.
    bool fillsMeasure = false;

    std::string name() const override;

    // Rests are not in the document, so they have no ID. See docs/decisions/0036-implicit-rests.md.
    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    Margin margin() const override;
    Fraction length() const override;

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
    // The accidental written before the note, or nullptr.
    const Glyph *accidental = nullptr;
    // The x of the accidental from the origin of the notehead. NoteEventLayout sets it, to keep the accidentals of a chord apart.
    float accidentalX = 0;

    std::string name() const override;

    ID modelID() const override;
    AlignmentKey alignmentKey() const override;
    float leftBearing() const override;
    void measure() override;
    void draw(DrawContext &dc) const override;
    float baseline() const override;

    // Where a tie above or below from this note starts and where one to this note ends, from the origin of the glyph.
    Point tieStart(bool above) const;
    Point tieEnd(bool above) const;

private:
    const NoteValue &duration() const;
};
