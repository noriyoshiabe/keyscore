#include "Beam.h"

#include "Beaming.h"
#include "DrawContext.h"
#include "Layout.h"
#include "LayoutContext.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <ranges>
#include <utility>
#include <vector>

Beam::Beam(std::shared_ptr<LayoutContext> ctx, std::vector<std::shared_ptr<StemmedLayout>> noteEvents)
    : noteEvents(std::move(noteEvents)), ctx(std::move(ctx))
{
}

// The rule of one note event, for the notes of all of them.
bool Beam::stemUp() const
{
    auto &first = *noteEvents.front();
    if (first.multipleVoices) {
        return first.voiceIndex % 2 == 0;
    }
    auto highest = std::ranges::max(noteEvents | std::views::transform([](auto &noteEvent) { return noteEvent->highestY(); }));
    auto lowest = std::ranges::min(noteEvents | std::views::transform([](auto &noteEvent) { return noteEvent->lowestY(); }));
    return highest - first.middleY() < first.middleY() - lowest;
}

// The heights below count from the notes to the beam, so they are y for stems up and -y for stems down.
// The beam is a line `level` + `slant` * (x - x0) / width through the ends of the stems.
void Beam::place()
{
    // The slant is half of the interval between the outer notes, up to a staff space, and flatter for notes close together.
    constexpr float SlantPerInterval = 0.5;
    constexpr float MaxSlant = 1;
    constexpr float MaxSlope = 0.25;
    // The room between a notehead and the innermost beam, and the shortest stem.
    constexpr float NoteGap = 1.75;
    constexpr float MinStemLength = 2.75;

    auto up = stemUp();
    float direction = up ? 1 : -1;
    auto step = ctx->beamThickness() + ctx->beamSpacing();

    struct Stem {
        float x;
        float height;
        float naturalLength;
        float minLength;
    };
    std::vector<Stem> stems;
    for (auto &noteEvent : noteEvents) {
        auto beams = static_cast<float>(beamCount(noteEvent->duration.base));
        // Two beams fit on a stem of the usual length, and each further one makes it longer.
        stems.push_back({noteEvent->stemPosition(), direction * (up ? noteEvent->highestY() : noteEvent->lowestY()),
                         StemmedLayout::StemLength + std::max(0.0f, beams - 2) * step,
                         std::max(MinStemLength, NoteGap + ctx->beamThickness() + (beams - 1) * step)});
    }

    auto &first = stems.front();
    auto &last = stems.back();
    auto width = last.x - first.x;
    auto maxSlant = std::min(MaxSlant, width * MaxSlope);
    auto slant = std::clamp((last.height - first.height) * SlantPerInterval, -maxSlant, maxSlant);
    // A slanted beam would hide that an inner note is the closest to it.
    if (std::ranges::any_of(stems, [&](auto &stem) { return std::max(first.height, last.height) < stem.height; })) {
        slant = 0;
    }

    auto level = (first.height + first.naturalLength + last.height + last.naturalLength - slant) / 2;
    for (auto &stem : stems) {
        auto rise = slant * (stem.x - first.x) / width;
        // Like a single stem, each reaches at least the middle of the staff.
        level = std::max({level, stem.height + stem.minLength - rise, direction * noteEvents.front()->middleY() - rise});
    }

    left = first.x;
    leftY = direction * level;
    slope = direction * slant / width;
}

float Beam::yAt(float x) const
{
    return leftY + slope * (x - left);
}

void Beam::draw(DrawContext &dc) const
{
    constexpr float HookLength = 1.1;

    auto halfStem = ctx->stemThickness() / 2;
    auto beamsBetween = [&](std::size_t index) { return noteEvents[index]->beamsToNext; };
    auto maxBeams = std::ranges::max(noteEvents | std::views::transform([](auto &noteEvent) { return beamCount(noteEvent->duration.base); }));

    for (int level = 0; level < maxBeams; ++level) {
        for (std::size_t i = 0; i < noteEvents.size(); ++i) {
            auto &noteEvent = *noteEvents[i];
            if (beamCount(noteEvent.duration.base) <= level) {
                continue;
            }

            auto from = i;
            while (i + 1 < noteEvents.size() && level < beamsBetween(i)) {
                ++i;
            }
            auto x = noteEvents[from]->stemPosition();
            if (from < i) {
                drawLine(dc, level, x - halfStem, noteEvents[i]->stemPosition() + halfStem);
                continue;
            }

            // No neighbor has this beam, so it is a hook. At an end of the beam, it can only point inward.
            auto isLast = i + 1 == noteEvents.size();
            auto forward = i == 0 || (!isLast && noteEvent.hookForward);
            auto room = std::abs(noteEvents[forward ? i + 1 : i - 1]->stemPosition() - x);
            auto length = std::min(HookLength, room / 2);
            if (forward) {
                drawLine(dc, level, x - halfStem, x + length);
            }
            else {
                drawLine(dc, level, x - length, x + halfStem);
            }
        }
    }
}

// The beam number `level`, from 0 for the outer one, as a parallelogram with upright ends.
void Beam::drawLine(DrawContext &dc, int level, float from, float to) const
{
    float inward = stemUp() ? -1 : 1;
    auto outer = inward * static_cast<float>(level) * (ctx->beamThickness() + ctx->beamSpacing());
    auto inner = outer + inward * ctx->beamThickness();
    dc.fillPath([&]() {
        dc.moveTo({from, yAt(from) + outer});
        dc.lineTo({to, yAt(to) + outer});
        dc.lineTo({to, yAt(to) + inner});
        dc.lineTo({from, yAt(from) + inner});
    });
}
