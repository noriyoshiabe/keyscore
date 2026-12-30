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
    // How many beams join this note to the next one. A note joined on neither side has a flag.
    int beamsToNext = 0;
    // Where the beams that no neighbor shares point, as short hooks.
    bool hookForward = false;
};

// Rests are not in the document, so they have no ID. See docs/decisions/0036-implicit-rests.md.
struct RestPlan {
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
};

template <>
struct std::formatter<NotePlan> : util::plain_formatter {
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
        b.appendln("beamsToNext: {}", note.beamsToNext);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<RestPlan> : util::plain_formatter {
    auto format(const RestPlan &rest, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("time: {}", rest.time);
        b.appendln("duration:");
        b.indent([&]() {
            b.appendln("{}", rest.duration);
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<VoicePlan> : util::plain_formatter {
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
struct std::formatter<StaffPlan> : util::plain_formatter {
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
struct std::formatter<PartPlan> : util::plain_formatter {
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
struct std::formatter<MeasurePlan> : util::plain_formatter {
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
struct std::formatter<LayoutPlan> : util::plain_formatter {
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
