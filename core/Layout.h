#pragma once

#include "Document.h"
#include "LayoutContext.h"
#include "MusicFont.h"
#include "Type.h"

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class Layout;
class MeasureLayout;
class TimeSignatureLayout;
class BarlineLayout;
class StaffLayout;
class ClefEventLayout;
class NoteEventLayout;
class NoteLayout;

enum class AlignmentType : int {
    ClefEvent,
    Barline,
    TimeSignature,
    NoteEvent,
};

using AlignmentKey = std::pair<Fraction, AlignmentType>;

struct Spring {
    float left = 1.0;
    float right = 1.0;
};

struct Alignment {
    Fraction time;
    AlignmentType type;
    float x;
    float width;
    std::vector<std::weak_ptr<const Layout>> layouts;
    Spring spring;

    inline AlignmentKey key() {
        return AlignmentKey(time, type);
    }
};

class Layout : public std::enable_shared_from_this<Layout> {
public:
    class Visitor {
    public:
        virtual ~Visitor() = default;
        virtual void visit(MeasureLayout &layout) = 0;
        virtual void visit(StaffLayout &layout) = 0;
        virtual void visit(TimeSignatureLayout &layout) = 0;
        virtual void visit(BarlineLayout &layout) = 0;
        virtual void visit(ClefEventLayout &layout) = 0;
        virtual void visit(NoteEventLayout &layout) = 0;
        virtual void visit(NoteLayout &layout) = 0;
    };

    virtual ~Layout() = default;

    std::shared_ptr<LayoutContext> ctx;

    std::weak_ptr<Layout> parent;
    std::vector<std::shared_ptr<Layout>> children;

    std::shared_ptr<Alignment> alignment;
    BBox bBox;

    virtual std::string name() const;
    virtual std::string attributes() const;
    std::string description() const;

    virtual void accept(Visitor &visitor) {}
    virtual float minWidth() const { return 0; }
    virtual float baseline() const { return -bBox.SW.y; }

    template<typename T>
    constexpr std::shared_ptr<T> shared() noexcept {
        return std::static_pointer_cast<T>(shared_from_this());
    }

    template<typename T>
    constexpr bool is() const noexcept { return typeid(*this) == typeid(T); }

    template<typename T>
    constexpr T &as() const noexcept { return *static_cast<T *>(this); }

    template<typename T>
    constexpr std::shared_ptr<T> findAncestor() const noexcept {
        auto p = parent.lock();
        while (p) {
            if (p->is<T>())
                return std::static_pointer_cast<T>(p);
            p = p->parent.lock();
        }
        return nullptr;
    }
};

class MeasureLayout : public Layout {
public:
    int measureNumber;
    std::map<AlignmentKey, std::shared_ptr<Alignment>> alignments;

    std::string name() const override;

    void accept(Visitor &visitor) override;
    float minWidth() const override;
};

class StaffLayout : public Layout {
public:
    int partIndex;
    int staffIndex;

    std::string name() const override;

    void accept(Visitor &visitor) override;
};

class TimeSignatureLayout : public Layout {
public:
    TimeSignatureLayout(const Glyph &glyphCount, const Glyph &glyphUnit)
        : glyphCount(glyphCount), glyphUnit(glyphUnit) {}

    const Glyph &glyphCount;
    const Glyph &glyphUnit;

    std::shared_ptr<const TimeSignature> timeSignature;

    std::string name() const override;

    void accept(Visitor &visitor) override;
    float minWidth() const override;
};

class BarlineLayout : public Layout {
public:
    std::shared_ptr<const Barline> barline;

    std::string name() const override;

    void accept(Visitor &visitor) override;
    float minWidth() const override;
};

class ClefEventLayout : public Layout {
public:
    ClefEventLayout(const Glyph &glyph) : glyph(glyph) {}
    const Glyph &glyph;

    std::shared_ptr<const ClefEvent> clefEvent;

    std::string name() const override;

    void accept(Visitor &visitor) override;
    float minWidth() const override;
};

class NoteEventLayout : public Layout {
public:
    int voiceIndex;
    std::shared_ptr<const NoteEvent> noteEvent;

    std::string name() const override;

    void accept(Visitor &visitor) override;
    float minWidth() const override;
};

class NoteLayout : public Layout {
public:
    NoteLayout(const Glyph &glyph) : glyph(glyph) {}
    const Glyph &glyph;

    std::shared_ptr<const Note> note;

    void accept(Visitor &visitor) override;

    std::string name() const override;
    float minWidth() const override;
    float baseline() const override;
};
