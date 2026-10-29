#pragma once

#include "Document.h"
#include "Util.h"

#include <format>
#include <map>
#include <memory>
#include <vector>

struct VoicePlan {
    std::vector<std::shared_ptr<const NoteEvent>> noteEvents;
};

struct StaffPlan {
    std::shared_ptr<const Staff> staff;
    std::shared_ptr<const TimeSignature> timeSignature;
    std::shared_ptr<const Barline> barline;
    std::vector<std::shared_ptr<const ClefEvent>> clefEvents;
    std::map<int, VoicePlan> voices;
};

struct PartPlan {
    std::map<int, StaffPlan> staffs;
};

struct MeasurePlan {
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
struct std::formatter<VoicePlan> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const VoicePlan &voice, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("noteEvents:");
        b.indent([&]() {
            for (auto &noteEvent : voice.noteEvents) {
                b.list([&]() {
                    b.appendln("{}", *noteEvent);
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
