#pragma once

#include "Document.h"
#include "MusicFont.h"

struct TimeSlot {
    std::vector<const ClefEvent *> clefEvents;
    std::vector<const NoteEvent *> noteEvents;

    float advanceClef;
    float advanceTimeSignature;
    float advanceVoice;
};

class ViewContext {
public:
    std::shared_ptr<Document> document;
    std::shared_ptr<const MusicFont> font;

    std::map<Fraction, TimeSlot> timeline;
};

template <>
struct std::formatter<TimeSlot> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &timeSlot, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("clefEvents:");
        b.indent([&]() {
            for (auto &clefEvent : timeSlot.clefEvents) {
                b.list([&]() {
                    b.appendln("{}", *clefEvent);
                });
            }
        });
        b.appendln("noteEvents:");
        b.indent([&]() {
            for (auto &noteEvent : timeSlot.noteEvents) {
                b.list([&]() {
                    b.appendln("{}", *noteEvent);
                });
            }
        });
        b.appendln("advanceClef: {}", timeSlot.advanceClef);
        b.appendln("advanceTimeSignature: {}", timeSlot.advanceTimeSignature);
        b.appendln("advanceVoice: {}", timeSlot.advanceVoice);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<ViewContext> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &vc, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("timeline:");
        b.indent([&]() {
            for (auto &[time, timeSlot] : vc.timeline) {
                b.appendln("{}:", time);
                b.indent([&]() {
                    b.appendln("{}", timeSlot);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};
