#include "PainterContext.h"
#include "TestSupport.h"

#include "core/MusicFont.h"
#include "core/Type.h"

#include <QColor>
#include <QImage>
#include <QPainter>
#include <gtest/gtest.h>

#include <functional>

namespace {

constexpr Color Red = {1, 0, 0, 1};
constexpr Color Blue = {0, 0, 1, 1};

QImage draw(const std::function<void(PainterContext &)> &func)
{
    QImage image(100, 100, QImage::Format_ARGB32);
    image.fill(Qt::white);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    PainterContext ctx(&painter);
    func(ctx);
    painter.end();

    return image;
}

QColor white()
{
    return Qt::white;
}

}

// The checks stay away from the edges of the shapes, where anti-aliasing changes the pixels.

TEST(PainterContextTest, StrokesWithTheDefaultPen)
{
    // Scaled by 10, the default width of 1 is 10 pixels, and the caps are flat.
    auto image = draw([](PainterContext &ctx) {
        ctx.scale({10, 10});
        ctx.strokeLine({3, 5}, {7, 5});
    });

    EXPECT_EQ(image.pixelColor(50, 50), QColor(Qt::black));
    EXPECT_EQ(image.pixelColor(50, 47), QColor(Qt::black));
    EXPECT_EQ(image.pixelColor(50, 52), QColor(Qt::black));
    EXPECT_EQ(image.pixelColor(50, 42), white());
    EXPECT_EQ(image.pixelColor(50, 58), white());
    EXPECT_EQ(image.pixelColor(27, 50), white());
    EXPECT_EQ(image.pixelColor(73, 50), white());
}

TEST(PainterContextTest, StrokeLineUsesColorAndWidth)
{
    auto image = draw([](PainterContext &ctx) {
        ctx.setStrokeColor(Red);
        ctx.setStrokeWidth(10);
        ctx.strokeLine({10, 50}, {90, 50});
    });

    EXPECT_EQ(image.pixelColor(50, 50), QColor(Qt::red));
    EXPECT_EQ(image.pixelColor(50, 47), QColor(Qt::red));
    EXPECT_EQ(image.pixelColor(50, 52), QColor(Qt::red));
    EXPECT_EQ(image.pixelColor(50, 40), white());
    EXPECT_EQ(image.pixelColor(50, 60), white());
}

TEST(PainterContextTest, StrokeLineHasFlatCaps)
{
    auto image = draw([](PainterContext &ctx) {
        ctx.setStrokeWidth(20);
        ctx.strokeLine({30, 50}, {70, 50});
    });

    EXPECT_EQ(image.pixelColor(35, 50), QColor(Qt::black));
    EXPECT_EQ(image.pixelColor(25, 50), white());
    EXPECT_EQ(image.pixelColor(75, 50), white());
}

TEST(PainterContextTest, StrokeRectDrawsOnlyTheOutline)
{
    auto image = draw([](PainterContext &ctx) {
        ctx.setStrokeColor(Blue);
        ctx.setStrokeWidth(6);
        ctx.strokeRect({{20, 20}, {60, 60}});
    });

    EXPECT_EQ(image.pixelColor(20, 50), QColor(Qt::blue));
    EXPECT_EQ(image.pixelColor(80, 50), QColor(Qt::blue));
    EXPECT_EQ(image.pixelColor(50, 20), QColor(Qt::blue));
    EXPECT_EQ(image.pixelColor(50, 80), QColor(Qt::blue));
    EXPECT_EQ(image.pixelColor(50, 50), white());
    EXPECT_EQ(image.pixelColor(10, 50), white());
}

TEST(PainterContextTest, FillPathFillsTheInside)
{
    auto image = draw([](PainterContext &ctx) {
        ctx.setFillColor(Red);
        ctx.fillPath([&] {
            ctx.moveTo({20, 20});
            ctx.lineTo({80, 20});
            ctx.lineTo({80, 80});
            ctx.lineTo({20, 80});
        });
    });

    EXPECT_EQ(image.pixelColor(50, 50), QColor(Qt::red));
    EXPECT_EQ(image.pixelColor(10, 50), white());
    EXPECT_EQ(image.pixelColor(90, 50), white());
}

TEST(PainterContextTest, FillPathDrawsCurves)
{
    auto image = draw([](PainterContext &ctx) {
        ctx.fillPath([&] {
            ctx.moveTo({10, 80});
            ctx.curveTo({50, -40}, {90, 80});
        });
    });

    // The top of the quadratic Bézier curve is halfway to its control point: y = (80 + -40) / 2 = 20.
    EXPECT_EQ(image.pixelColor(50, 30), QColor(Qt::black));
    EXPECT_EQ(image.pixelColor(50, 10), white());
    EXPECT_EQ(image.pixelColor(15, 30), white());
}

TEST(PainterContextTest, FillGlyphAtDrawsTheGlyphAtThePoint)
{
    const auto &glyph = test::font()->glyphs.at(GlyphID::noteheadBlack);
    constexpr float PixelPerStaffSpace = 20;
    constexpr Point At = {50, 50};

    auto image = draw([&](PainterContext &ctx) {
        ctx.setFillColor(Red);
        ctx.scale({PixelPerStaffSpace, -PixelPerStaffSpace});
        ctx.fillGlyphAt(glyph, {At.x / PixelPerStaffSpace, -At.y / PixelPerStaffSpace});
    });

    auto center = At.x + (glyph.bBox.SW.x + glyph.bBox.NE.x) / 2 * PixelPerStaffSpace;
    EXPECT_EQ(image.pixelColor(static_cast<int>(center), static_cast<int>(At.y)), QColor(Qt::red));
    EXPECT_EQ(image.pixelColor(static_cast<int>(At.x - 5), static_cast<int>(At.y)), white());
    EXPECT_EQ(image.pixelColor(static_cast<int>(center), static_cast<int>(At.y - glyph.bBox.NE.y * PixelPerStaffSpace - 5)), white());
}

TEST(PainterContextTest, TranslateAndScaleMoveTheDrawing)
{
    auto image = draw([](PainterContext &ctx) {
        ctx.translate({20, 30});
        ctx.scale({2, 2});
        ctx.setStrokeWidth(4);
        ctx.strokeLine({0, 10}, {20, 10});
    });

    // y = 30 + 2 * 10 = 50, x from 20 to 20 + 2 * 20 = 60, and the width is 2 * 4 = 8.
    EXPECT_EQ(image.pixelColor(40, 50), QColor(Qt::black));
    EXPECT_EQ(image.pixelColor(40, 52), QColor(Qt::black));
    EXPECT_EQ(image.pixelColor(40, 58), white());
    EXPECT_EQ(image.pixelColor(70, 50), white());
    EXPECT_EQ(image.pixelColor(10, 50), white());
}

TEST(PainterContextTest, RestoreBringsBackStateAndTransform)
{
    auto image = draw([](PainterContext &ctx) {
        ctx.setStrokeColor(Red);
        ctx.setStrokeWidth(10);

        ctx.save();
        ctx.translate({0, 50});
        ctx.setStrokeColor(Blue);
        ctx.setStrokeWidth(2);
        ctx.strokeLine({10, 30}, {90, 30});
        ctx.restore();

        ctx.strokeLine({10, 30}, {90, 30});
    });

    EXPECT_EQ(image.pixelColor(50, 80), QColor(Qt::blue)) << "drawn inside save and restore";
    EXPECT_EQ(image.pixelColor(50, 84), white()) << "the width inside save and restore is 2";
    EXPECT_EQ(image.pixelColor(50, 30), QColor(Qt::red)) << "the color comes back";
    EXPECT_EQ(image.pixelColor(50, 33), QColor(Qt::red)) << "the width comes back";
}
