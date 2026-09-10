#pragma once

#include "Document.h"
#include "MusicFont.h"
#include "Type.h"

using EventRef = std::variant<
    const ClefEvent *,
    const NoteEvent *
>;

struct Element {
    EventRef event;
    int partIndex;
    int voiceIndex;
};

struct TimeSlot {
    Fraction time;
    std::vector<Element> elements;
};

struct Blackboard {
    std::map<Fraction, TimeSlot> timeline;

    static Blackboard build(const Document &document, const MusicFont &font);

private:
    void buildTimeline(const Document &document);

    Element toElement(const MeasureEvent *measureEvent, int partIndex);
    Element toElement(const ClefEvent *clefEvent, int partIndex);
    Element toElement(const VoiceEvent *voiceEvent, int partIndex, int voiceIndex);
    Element toElement(const NoteEvent *noteEvent, int partIndex, int voiceIndex);
};

template <>
struct std::formatter<Element> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &element, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        std::visit(util::overloaded {
            [&](const ClefEvent *e) {
                b.appendln("event:");
                b.indent([&]() {
                    b.appendln("{}", *e);
                });
                b.appendln("partIndex: {}", element.partIndex);
            },
            [&](const NoteEvent *e) {
                b.appendln("event:");
                b.indent([&]() {
                    b.appendln("{}", *e);
                });
                b.appendln("partIndex: {}", element.partIndex);
                b.appendln("voiceIndex: {}", element.voiceIndex);
            },
        }, element.event);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<TimeSlot> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &timeSlot, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("time:{}", timeSlot.time);
        b.appendln("elements:");
        b.indent([&]() {
            for (auto &element : timeSlot.elements) {
                b.list([&]() {
                    b.appendln("{}", element);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Blackboard> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &blackboard, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("timeline:");
        b.indent([&]() {
            for (auto &[time, timeSlot] : blackboard.timeline) {
                b.appendln("{}:", time);
                b.indent([&]() {
                    b.appendln("{}", timeSlot);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};
