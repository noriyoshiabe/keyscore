#include "core/LineBreaker.h"

#include <gtest/gtest.h>

#include <limits>
#include <vector>

TEST(LineBreakerTest, FillsEachLineWithTheMeasuresThatFit)
{
    std::vector<float> measures = {10, 10, 10, 10, 10};
    std::vector<float> headers = {5, 5, 5, 5, 5};

    EXPECT_EQ(LineBreaker::breakLines(measures, headers, 28), (std::vector<int>{0, 2, 4}));
}

TEST(LineBreakerTest, AMeasureThatEndsAtTheEndOfTheLineFits)
{
    std::vector<float> measures = {10, 10, 10};
    std::vector<float> headers = {5, 5, 5};

    EXPECT_EQ(LineBreaker::breakLines(measures, headers, 25), (std::vector<int>{0, 2}));
}

TEST(LineBreakerTest, PutsAMeasureWiderThanTheLineOnALineOfItsOwn)
{
    std::vector<float> measures = {10, 40, 10};
    std::vector<float> headers = {5, 5, 5};

    EXPECT_EQ(LineBreaker::breakLines(measures, headers, 30), (std::vector<int>{0, 1, 2}));
}

TEST(LineBreakerTest, UsesTheHeaderOfTheMeasureThatStartsTheLine)
{
    // The second line starts with measure 2, whose header is wider, so measure 3 does not fit with it.
    std::vector<float> measures = {10, 10, 10, 10};
    std::vector<float> headers = {5, 5, 15, 5};

    EXPECT_EQ(LineBreaker::breakLines(measures, headers, 30), (std::vector<int>{0, 2, 3}));
}

TEST(LineBreakerTest, AnInfiniteLinePutsAllMeasuresInOneLine)
{
    std::vector<float> measures(100, 10);
    std::vector<float> headers(100, 5);

    EXPECT_EQ(LineBreaker::breakLines(measures, headers, std::numeric_limits<float>::infinity()), (std::vector<int>{0}));
}

TEST(LineBreakerTest, NoMeasuresMakeNoLines)
{
    EXPECT_TRUE(LineBreaker::breakLines({}, {}, 100).empty());
}
