#include "core/LineBreaker.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <vector>

namespace {

// Measures without key changes, so that a measure is as wide at the start of a line as anywhere else.
std::vector<LineBreaker::Measure> measuresOf(const std::vector<float> &widths, const std::vector<float> &headerWidths)
{
    std::vector<LineBreaker::Measure> measures;
    for (std::size_t i = 0; i < widths.size(); ++i) {
        measures.push_back({widths[i], widths[i], headerWidths[i]});
    }
    return measures;
}

}

TEST(LineBreakerTest, FillsEachLineWithTheMeasuresThatFit)
{
    std::vector<float> measures = {10, 10, 10, 10, 10};
    std::vector<float> headers = {5, 5, 5, 5, 5};

    EXPECT_EQ(LineBreaker::breakLines(measuresOf(measures, headers), 28), (std::vector<int>{0, 2, 4}));
}

TEST(LineBreakerTest, AMeasureThatEndsAtTheEndOfTheLineFits)
{
    std::vector<float> measures = {10, 10, 10};
    std::vector<float> headers = {5, 5, 5};

    EXPECT_EQ(LineBreaker::breakLines(measuresOf(measures, headers), 25), (std::vector<int>{0, 2}));
}

TEST(LineBreakerTest, PutsAMeasureWiderThanTheLineOnALineOfItsOwn)
{
    std::vector<float> measures = {10, 40, 10};
    std::vector<float> headers = {5, 5, 5};

    EXPECT_EQ(LineBreaker::breakLines(measuresOf(measures, headers), 30), (std::vector<int>{0, 1, 2}));
}

TEST(LineBreakerTest, UsesTheHeaderOfTheMeasureThatStartsTheLine)
{
    // The second line starts with measure 2, whose header is wider, so measure 3 does not fit with it.
    std::vector<float> measures = {10, 10, 10, 10};
    std::vector<float> headers = {5, 5, 15, 5};

    EXPECT_EQ(LineBreaker::breakLines(measuresOf(measures, headers), 30), (std::vector<int>{0, 2, 3}));
}

TEST(LineBreakerTest, AnInfiniteLinePutsAllMeasuresInOneLine)
{
    std::vector<float> measures(100, 10);
    std::vector<float> headers(100, 5);

    EXPECT_EQ(LineBreaker::breakLines(measuresOf(measures, headers), std::numeric_limits<float>::infinity()), (std::vector<int>{0}));
}

TEST(LineBreakerTest, NoMeasuresMakeNoLines)
{
    EXPECT_TRUE(LineBreaker::breakLines({}, 100).empty());
}

TEST(LineBreakerTest, UsesTheWidthAtTheLineStartForTheFirstMeasure)
{
    // Measure 2 has a key change, which the header shows when the measure starts a line.
    // Without it, measure 3 fits on the line of measure 2.
    auto measures = measuresOf({10, 10, 10, 10}, {5, 5, 5, 5});
    measures[2] = {20, 10, 5};

    EXPECT_EQ(LineBreaker::breakLines(measures, 30), (std::vector<int>{0, 2}));
}

TEST(LineBreakerTest, GivesUpMeasuresForACourtesyKeySignature)
{
    // Measures 0 and 1 fit on the first line, but not with the courtesy key signature for the key change in measure 2.
    auto measures = measuresOf({10, 10, 10, 10}, {5, 5, 5, 5});
    measures[2].courtesyWidth = 8;

    EXPECT_EQ(LineBreaker::breakLines(measures, 30), (std::vector<int>{0, 1, 3}));
}
