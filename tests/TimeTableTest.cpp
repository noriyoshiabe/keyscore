#include "core/Document.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <initializer_list>
#include <memory>
#include <tuple>

namespace {

TimeTable makeTimeTable(std::initializer_list<std::tuple<Fraction, int, int>> signatures)
{
    TimeTable table;
    for (auto &[time, count, unit] : signatures) {
        auto signature = std::make_shared<TimeSignature>();
        signature->time = time;
        signature->count = count;
        signature->unit = unit;
        table.timeSignatures[time] = signature;
    }
    return table;
}

}

TEST(TimeTableTest, SingleTimeSignature)
{
    auto table = makeTimeTable({{Fraction::zero(), 4, 4}});

    EXPECT_EQ(table.timeForMeasure(1), Fraction::zero());
    EXPECT_EQ(table.timeForMeasure(3), Fraction(2, 1));

    EXPECT_EQ(table.measureForTime(Fraction::zero()), 1);
    EXPECT_EQ(table.measureForTime(Fraction(3, 4)), 1);
    EXPECT_EQ(table.measureForTime(Fraction(1, 1)), 2);

    EXPECT_EQ(table.timeInMeasure(Fraction(5, 4)), Fraction(1, 4));
}

TEST(TimeTableTest, TimeSignatureChange)
{
    // Measures 1-2 in 4/4, from measure 3 in 3/4.
    auto table = makeTimeTable({{Fraction::zero(), 4, 4}, {Fraction(2, 1), 3, 4}});

    EXPECT_EQ(table.timeForMeasure(3), Fraction(2, 1));
    EXPECT_EQ(table.timeForMeasure(4), Fraction(11, 4));

    EXPECT_EQ(table.measureForTime(Fraction(7, 4)), 2);
    EXPECT_EQ(table.measureForTime(Fraction(2, 1)), 3);
    EXPECT_EQ(table.measureForTime(Fraction(11, 4)), 4);

    EXPECT_EQ(table.timeInMeasure(Fraction(5, 2)), Fraction(1, 2));
    EXPECT_EQ(table.timeInMeasure(Fraction(11, 4)), Fraction::zero());
}

TEST(TimeTableTest, EmptyTableTreatsEverythingAsMeasureOne)
{
    TimeTable table;
    EXPECT_EQ(table.timeForMeasure(5), Fraction::zero());
    EXPECT_EQ(table.measureForTime(Fraction(9, 1)), 1);
}
