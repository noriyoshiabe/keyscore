#pragma once

#include "Document.h"
#include "Type.h"
#include "Util.h"

#include <format>
#include <map>
#include <memory>
#include <vector>

// A note event as it is written in one measure.
// A note event that does not fit in one measure or one note value becomes several pieces.
struct NotePlan {
    std::shared_ptr<const NoteEvent> noteEvent;
    Fraction time;
    NoteValue duration;
    bool tiedToNext = false;
};

struct RestPlan {
    // ID::zero() for a rest that only fills a gap, which is not in the document.
    ID id;
    Fraction time;
    NoteValue duration;
};

struct VoicePlan {
    std::vector<NotePlan> notes;
    std::vector<RestPlan> rests;
};

struct StaffPlan {
    std::shared_ptr<const Staff> staff;
    std::shared_ptr<const TimeSignature> timeSignature;
    // A key change in the measure. The key at the start of the piece is only in the system header.
    std::shared_ptr<const KeySignature> keySignature;
    std::shared_ptr<const Barline> barline;
    std::vector<std::shared_ptr<const ClefEvent>> clefEvents;
    std::map<int, VoicePlan> voices;
};

struct PartPlan {
    std::map<int, StaffPlan> staffs;
};

struct MeasurePlan {
    Fraction start;
    Fraction end;
    std::map<int, PartPlan> parts;
};

struct LayoutPlan {
    std::map<int, MeasurePlan> measures;

    static LayoutPlan build(const Document &document);

private:
    void allocateSlots(const Document &document);
    void assignMeasureEvents(const Document &document);
    void assignTimeEvents(const Document &document);
    void assignNoteEvent(const Document &document, std::shared_ptr<const NoteEvent> noteEvent, int partIndex, int staffIndex, int voiceIndex);
    void fillGaps(const Document &document);
};

template <>
struct std::formatter<NotePlan> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const NotePlan &note, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("noteEvent: {}", note.noteEvent->id);
        b.appendln("time: {}", note.time);
        b.appendln("duration:");
        b.indent([&]() {
            b.appendln("{}", note.duration);
        });
        b.appendln("tiedToNext: {}", note.tiedToNext);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<RestPlan> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const RestPlan &rest, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("id: {}", rest.id);
        b.appendln("time: {}", rest.time);
        b.appendln("duration:");
        b.indent([&]() {
            b.appendln("{}", rest.duration);
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<VoicePlan> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const VoicePlan &voice, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("notes:");
        b.indent([&]() {
            for (auto &note : voice.notes) {
                b.list([&]() {
                    b.appendln("{}", note);
                });
            }
        });
        b.appendln("rests:");
        b.indent([&]() {
            for (auto &rest : voice.rests) {
                b.list([&]() {
                    b.appendln("{}", rest);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<StaffPlan> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const StaffPlan &staff, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        if (staff.timeSignature) {
            b.appendln("timeSignature:");
            b.indent([&]() {
                b.appendln("{}", *staff.timeSignature);
            });
        }
        if (staff.keySignature) {
            b.appendln("keySignature:");
            b.indent([&]() {
                b.appendln("{}", *staff.keySignature);
            });
        }
        if (staff.barline) {
            b.appendln("barline:");
            b.indent([&]() {
                b.appendln("{}", *staff.barline);
            });
        }
        b.appendln("clefEvents:");
        b.indent([&]() {
            for (auto &clefEvent : staff.clefEvents) {
                b.list([&]() {
                    b.appendln("{}", *clefEvent);
                });
            }
        });
        b.appendln("voices:");
        b.indent([&]() {
            for (auto &[index, voice] : staff.voices) {
                b.appendln("{}:", index);
                b.indent([&]() {
                    b.appendln("{}", voice);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<PartPlan> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const PartPlan &part, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("staffs:");
        b.indent([&]() {
            for (auto &[index, staff] : part.staffs) {
                b.appendln("{}:", index);
                b.indent([&]() {
                    b.appendln("{}", staff);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<MeasurePlan> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const MeasurePlan &measure, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("start: {}", measure.start);
        b.appendln("end: {}", measure.end);
        b.appendln("parts:");
        b.indent([&]() {
            for (auto &[index, part] : measure.parts) {
                b.appendln("{}:", index);
                b.indent([&]() {
                    b.appendln("{}", part);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<LayoutPlan> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const LayoutPlan &plan, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("plan:");
        b.indent([&]() {
            b.appendln("measures:");
            b.indent([&]() {
                for (auto &[measureNumber, measure] : plan.measures) {
                    b.appendln("{}:", measureNumber);
                    b.indent([&]() {
                        b.appendln("{}", measure);
                    });
                }
            });
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};
